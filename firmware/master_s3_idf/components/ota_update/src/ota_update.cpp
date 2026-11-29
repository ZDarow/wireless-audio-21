#include "ota_update.h"

#include <string.h>
#include <stdio.h>

#include "esp_log.h"
#include "esp_http_client.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "esp_crt_bundle.h"
#include "mbedtls/md.h"
#include "esp_heap_caps.h"

static const char *TAG = "ota_update";

// Максимальный размер прошивки (оставляем запас под partition ota_0 ~1.5 МБ)
#define OTA_MAX_IMAGE_SIZE (1536 * 1024)

static esp_err_t http_download(const char *url, uint8_t *buf, size_t *out_size)
{
    if (url == nullptr || buf == nullptr || out_size == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }

    // Только HTTPS
    if (strncmp(url, "https://", 8) != 0) {
        ESP_LOGE(TAG, "OTA URL must use HTTPS, got: %s", url);
        return ESP_ERR_INVALID_ARG;
    }

    esp_http_client_config_t config = {};
    config.url = url;
    config.timeout_ms = 60000;
    config.keep_alive_enable = true;
    config.crt_bundle_attach = esp_crt_bundle_attach;

    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (!client) {
        ESP_LOGE(TAG, "esp_http_client_init failed");
        return ESP_ERR_NO_MEM;
    }

    esp_err_t ret = esp_http_client_open(client, 0);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "esp_http_client_open failed: %s", esp_err_to_name(ret));
        esp_http_client_cleanup(client);
        return ret;
    }

    int content_len = esp_http_client_fetch_headers(client);
    if (content_len <= 0) {
        ESP_LOGE(TAG, "no content length from server");
        esp_http_client_cleanup(client);
        return ESP_FAIL;
    }
    if ((size_t)content_len > OTA_MAX_IMAGE_SIZE) {
        ESP_LOGE(TAG, "image too large: %d bytes (max %u)", content_len, OTA_MAX_IMAGE_SIZE);
        esp_http_client_cleanup(client);
        return ESP_ERR_INVALID_SIZE;
    }

    size_t total = 0;
    while (total < (size_t)content_len) {
        int read = esp_http_client_read(client, (char*)(buf + total), content_len - total);
        if (read <= 0) break;
        total += (size_t)read;
    }

    esp_http_client_cleanup(client);
    *out_size = total;
    ESP_LOGI(TAG, "downloaded %zu bytes from %s", total, url);
    return ESP_OK;
}

static bool verify_hmac_signature(const uint8_t *data, size_t len,
                                   const char *signatureHex,
                                   const char *publicKeyHex)
{
    if (signatureHex == nullptr || strlen(signatureHex) != 64) {
        ESP_LOGE(TAG, "signature missing or invalid length (expected 64 hex chars)");
        return false;
    }
    if (publicKeyHex == nullptr || publicKeyHex[0] == '\0') {
        ESP_LOGE(TAG, "public key not configured, cannot verify signature");
        return false;
    }

    // Парсим HMAC ключ (hex, до 32 байт)
    uint8_t hmacKey[32];
    size_t keyLen = 0;
    for (size_t i = 0; i < 32 && publicKeyHex[i * 2] != '\0'; i++) {
        unsigned int byte;
        if (sscanf(publicKeyHex + i * 2, "%02x", &byte) != 1) {
            ESP_LOGE(TAG, "invalid publicKey hex at position %zu", i);
            return false;
        }
        hmacKey[i] = (uint8_t)byte;
        keyLen++;
    }

    // Парсим подпись (hex, 32 байта)
    uint8_t signature[32];
    for (size_t i = 0; i < 32; i++) {
        unsigned int byte;
        if (sscanf(signatureHex + i * 2, "%02x", &byte) != 1) {
            ESP_LOGE(TAG, "invalid signature hex at position %zu", i);
            return false;
        }
        signature[i] = (uint8_t)byte;
    }

    // Вычисляем HMAC-SHA256
    unsigned char computed[32];
    mbedtls_md_context_t ctx;
    mbedtls_md_init(&ctx);
    mbedtls_md_setup(&ctx, mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), 1);
    mbedtls_md_hmac_starts(&ctx, hmacKey, keyLen);
    mbedtls_md_hmac_update(&ctx, data, len);
    mbedtls_md_hmac_finish(&ctx, computed);
    mbedtls_md_free(&ctx);

    // Постоянное время сравнения
    int diff = 0;
    for (size_t i = 0; i < 32; i++) {
        diff |= computed[i] ^ signature[i];
    }

    if (diff != 0) {
        ESP_LOGE(TAG, "OTA signature verification failed");
        return false;
    }

    ESP_LOGI(TAG, "OTA signature verified successfully");
    return true;
}

esp_err_t ota_update_start(const char *url, const char *signatureHex,
                           const char *publicKeyHex)
{
    if (url == nullptr) {
        ESP_LOGE(TAG, "OTA URL is null");
        return ESP_ERR_INVALID_ARG;
    }

    // Если ключ настроен, подпись обязательна
    if (publicKeyHex != nullptr && publicKeyHex[0] != '\0') {
        if (signatureHex == nullptr || signatureHex[0] == '\0') {
            ESP_LOGE(TAG, "OTA signature required but not provided");
            return ESP_ERR_INVALID_ARG;
        }
    } else {
        ESP_LOGW(TAG, "OTA public key not configured — proceeding without signature verification");
    }

    // Выделяем буфер для образа (предпочитаем PSRAM)
    uint8_t *image_buf = (uint8_t*)heap_caps_malloc(OTA_MAX_IMAGE_SIZE,
                                                     MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!image_buf) {
        ESP_LOGW(TAG, "PSRAM allocation failed, trying DRAM");
        image_buf = (uint8_t*)malloc(OTA_MAX_IMAGE_SIZE);
    }
    if (!image_buf) {
        ESP_LOGE(TAG, "failed to allocate OTA image buffer (%u bytes)", OTA_MAX_IMAGE_SIZE);
        return ESP_ERR_NO_MEM;
    }

    size_t image_size = 0;
    esp_err_t ret = http_download(url, image_buf, &image_size);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "OTA download failed: %s", esp_err_to_name(ret));
        free(image_buf);
        return ret;
    }

    // Верификация подписи, если ключ настроен
    if (publicKeyHex != nullptr && publicKeyHex[0] != '\0') {
        if (!verify_hmac_signature(image_buf, image_size, signatureHex, publicKeyHex)) {
            free(image_buf);
            return ESP_ERR_INVALID_ARG;
        }
    }

    // Прошиваем образ через esp_ota_ops
    const esp_partition_t *ota_partition = esp_ota_get_next_update_partition(nullptr);
    if (!ota_partition) {
        ESP_LOGE(TAG, "No OTA partition found");
        free(image_buf);
        return ESP_ERR_NOT_FOUND;
    }

    esp_ota_handle_t ota_handle;
    ret = esp_ota_begin(ota_partition, OTA_SIZE_UNKNOWN, &ota_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "esp_ota_begin failed: %s", esp_err_to_name(ret));
        free(image_buf);
        return ret;
    }

    ret = esp_ota_write(ota_handle, image_buf, image_size);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "esp_ota_write failed: %s", esp_err_to_name(ret));
        esp_ota_abort(ota_handle);
        free(image_buf);
        return ret;
    }

    ret = esp_ota_end(ota_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "esp_ota_end failed: %s", esp_err_to_name(ret));
        free(image_buf);
        return ret;
    }

    ret = esp_ota_set_boot_partition(ota_partition);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "esp_ota_set_boot_partition failed: %s", esp_err_to_name(ret));
        free(image_buf);
        return ret;
    }

    free(image_buf);

    ESP_LOGI(TAG, "OTA update successful, marking as valid and rebooting...");
    esp_ota_mark_app_valid_cancel_rollback();
    esp_restart();

    return ESP_OK;
}
