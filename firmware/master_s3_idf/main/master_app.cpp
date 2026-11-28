// master_app.cpp — основная логика мастера (Этап 4: wiring через platform).
// Адаптировано из firmware/master_s3_idf/main/main.cpp (было 1110 строк).
// Здесь только инициализация и цикл; platform-зависимый код вынесен в platform/.
#include "master_app.h"

#include <stdio.h>
#include <string.h>
#include <memory>
#include <atomic>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_heap_caps.h"
#include "esp_ota_ops.h"
#include "cJSON.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "driver/uart.h"
#include "mbedtls/md.h"
#include "psa/crypto.h"

// platform-интерфейсы (уже переданы из main.cpp)
using audio21::platform::IWeb;

// DSP модули (из core/)
#include "wa/dsp/pcm_pipeline.hpp"
#include "wa/dsp/delay_line.hpp"
#include "wa/dsp/jitter_buffer.hpp"
#include "wa/dsp/volume_control.hpp"
#include "wa/dsp/crossover.hpp"
#include "wa/transport/audio_packet.hpp"
#include "wa/transport/auth.hpp"
#include "wa/config/node_config.hpp"

// Существующие компоненты Этапа 3
#include "driver/i2s_std.h"
#include "espnow_transport.h"
#include "i2s_output.h"
#include "udp_audio.h"
#include "web_server.h"  // audio21::WebServer class

// WebServerCallbacks берётся из wa/platform/i_web.hpp (через master_app.h),
// а не из web_server.h (плоская audio21::WebServerCallbacks — не используется).
// Это важно: оба определения WebServerCallbacks существуют в разных namespace.


// Этап 4: NVS конфигурация
#include "console_handler.h"
#include "nvs_manager.h"
#include "audio_pipeline.h"
#include "wifi_manager.h"
#include "nvs_config.h"

// Этап 4: Captive DNS
#include "dns_captive.h"

// Этап 5: mDNS
#include "mdns_raw.h"

// Этап 5: OTA
#include "ota_update.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-variable"

using namespace audio21;

// Внешние функции CSRF токена из web_server.cpp
extern const char* web_server_get_csrf_token(void);
extern bool web_server_validate_csrf_token(const char* token);

static const char *TAG = "master";

static constexpr uint32_t kSampleRate = 48000;
static constexpr uint32_t kJitterTargetMs = 30;
static constexpr uint32_t kDelaySubMs = 40;
static constexpr uint16_t kUdpAudioPort = 5004;

static constexpr size_t kBatchSamples = 117;

// Глобальное состояние (аналогично globals.h, но локально для этого файла)
static std::unique_ptr<DelayLine> g_delaySub;
static std::unique_ptr<DelayLine> g_delayLeft;
static std::unique_ptr<DelayLine> g_delayRight;
static std::unique_ptr<JitterBuffer> g_jitter;
static PcmPipeline g_pipeline;

static int16_t g_txLeft[kBatchSamples];
static int16_t g_txRight[kBatchSamples];
static std::atomic<size_t> g_txCount{0};
static uint32_t g_txPacketId = 0;
static uint32_t g_txPackets = 0;

static std::unique_ptr<EspNowTransport> g_espnow;
static std::unique_ptr<I2sOutput> g_i2sOut;
static std::unique_ptr<UdpAudio> g_udpAudio;
static std::unique_ptr<WebServer> g_webServer;

static std::unique_ptr<NvsConfig> g_nvsConfig;
static NodeConfig g_cfg;

static bool g_i2sOn = false;
static int g_volumePercent = 100;
static int g_crossoverHz = 90;
static char g_staIpAddr[16] = "";
static uint8_t g_wifi_channel = 6;
static bool g_wifi_inited;
static std::atomic<bool> g_wifi_reconfiguring{false};
static bool g_nvsDirty = false;
static bool g_nvsCritical = false;
static uint32_t g_nvsLastChangeMs = 0;
static constexpr uint32_t kNvsSaveDebounceMs = 500;
static uint32_t g_sta_connect_start_ms = 0;
static bool g_sta_connecting = false;
static constexpr uint32_t kStaConnectTimeoutMs = 30000;

static bool g_leftOnline = false;
static bool g_rightOnline = false;
static uint32_t g_lastLeftSeenMs = 0;
static uint32_t g_lastRightSeenMs = 0;
static std::atomic<uint32_t> g_heartbeatsRx{0};
static std::atomic<uint32_t> g_heartbeatsTx{0};
static uint16_t g_lastLeftSeq = 0;
static uint16_t g_lastRightSeq = 0;
static bool g_hasLeftSeq = false;
static bool g_hasRightSeq = false;
static uint32_t g_lastDiscoveryMs = 0;
static constexpr uint32_t kSatelliteTimeoutLocalMs = 6000;
static constexpr uint32_t kDiscoveryIntervalMs = 3000;

static char g_adminSalt[33] = {0};

static void initAdminSalt() {
    if (g_adminSalt[0] != '\0') return;
    uint8_t mac[6] = {0};
    esp_wifi_get_mac(WIFI_IF_AP, mac);
    bool allZero = true;
    for (int i = 0; i < 6; i++) if (mac[i] != 0) { allZero = false; break; }
    if (allZero) {
        strcpy(g_adminSalt, audio21::Auth::kSalt);
        return;
    }
    static const char* hex = "0123456789abcdef";
    for (int i = 0; i < 6; i++) {
        g_adminSalt[i * 2] = hex[mac[i] >> 4];
        g_adminSalt[i * 2 + 1] = hex[mac[i] & 0x0f];
    }
    g_adminSalt[12] = '\0';
}

static int netInternetStatusCallback(char* buf, size_t bufSize) {
    esp_netif_t* sta = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    bool connected = false, hasIp = false;
    if (sta) {
        esp_netif_ip_info_t ip_info;
        if (esp_netif_get_ip_info(sta, &ip_info) == ESP_OK && ip_info.ip.addr != 0) {
            connected = true; hasIp = true;
        }
    }
    return snprintf(buf, bufSize,
        "{\"connected\":%s,\"hasIp\":%s,\"interface\":\"%s\"}",
        connected ? "true" : "false", hasIp ? "true" : "false",
        connected ? "sta" : "none");
}

static esp_err_t netInternetCheckCallback(void) {
    esp_netif_t* sta = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    if (!sta) return ESP_FAIL;
    esp_netif_ip_info_t ip_info;
    if (esp_netif_get_ip_info(sta, &ip_info) != ESP_OK || ip_info.ip.addr == 0)
        return ESP_FAIL;
    return ESP_OK;
}

static int configExportCallback(char* buf, size_t bufSize) {
    return snprintf(buf, bufSize,
        "{\"version\":%" PRIu32 ",\"masterVolume\":%d,\"crossoverHz\":%d,\"mute\":%s,"
        "\"leftVolume\":%d,\"rightVolume\":%d,\"subVolume\":%d,"
        "\"delayLeftMs\":%d,\"delayRightMs\":%d,\"delaySubMs\":%d,"
        "\"wifiMode\":%d,\"wifiApSsid\":\"%s\",\"wifiApPassword\":\"%s\","
        "\"wifiSsid\":\"%s\",\"wifiPassword\":\"%s\","
        "\"hostname\":\"%s\",\"udpAuthKey\":\"%s\","
        "\"leftSatMac\":\"%02X:%02X:%02X:%02X:%02X:%02X\","
        "\"rightSatMac\":\"%02X:%02X:%02X:%02X:%02X:%02X\"}",
        g_cfg.version, g_cfg.masterVolume, g_cfg.crossoverHz, g_cfg.mute ? "true" : "false",
        g_cfg.leftVolume, g_cfg.rightVolume, g_cfg.subVolume,
        g_cfg.delayLeftMs, g_cfg.delayRightMs, g_cfg.delaySubMs,
        (int)g_cfg.wifiMode, g_cfg.wifiApSsid, g_cfg.wifiApPassword,
        g_cfg.wifiSsid, g_cfg.wifiPassword, g_cfg.hostname, g_cfg.udpAuthKey,
        g_cfg.leftSatMac.bytes[0], g_cfg.leftSatMac.bytes[1], g_cfg.leftSatMac.bytes[2],
        g_cfg.leftSatMac.bytes[3], g_cfg.leftSatMac.bytes[4], g_cfg.leftSatMac.bytes[5],
        g_cfg.rightSatMac.bytes[0], g_cfg.rightSatMac.bytes[1], g_cfg.rightSatMac.bytes[2],
        g_cfg.rightSatMac.bytes[3], g_cfg.rightSatMac.bytes[4], g_cfg.rightSatMac.bytes[5]);
}

static esp_err_t configImportCallback(const char* json) {
    cJSON* j = cJSON_Parse(json);
    if (!j) return ESP_ERR_INVALID_ARG;
    cJSON* vol = cJSON_GetObjectItemCaseSensitive(j, "masterVolume");
    if (vol && cJSON_IsNumber(vol)) {
        g_cfg.masterVolume = vol->valueint;
        g_pipeline.setVolume(g_cfg.masterVolume);
    }
    cJSON* xover = cJSON_GetObjectItemCaseSensitive(j, "crossoverHz");
    if (xover && cJSON_IsNumber(xover)) {
        g_cfg.crossoverHz = xover->valueint;
        g_pipeline.setCrossoverHz(g_cfg.crossoverHz);
    }
    cJSON* mute = cJSON_GetObjectItemCaseSensitive(j, "mute");
    if (mute && cJSON_IsBool(mute)) {
        g_cfg.mute = cJSON_IsTrue(mute);
        g_pipeline.setMute(g_cfg.mute);
    }
    cJSON* lv = cJSON_GetObjectItemCaseSensitive(j, "leftVolume");
    if (lv && cJSON_IsNumber(lv)) g_cfg.leftVolume = lv->valueint;
    cJSON* rv = cJSON_GetObjectItemCaseSensitive(j, "rightVolume");
    if (rv && cJSON_IsNumber(rv)) g_cfg.rightVolume = rv->valueint;
    cJSON* sv = cJSON_GetObjectItemCaseSensitive(j, "subVolume");
    if (sv && cJSON_IsNumber(sv)) g_cfg.subVolume = sv->valueint;
    cJSON_Delete(j);
    g_nvsDirty = true;
    g_nvsLastChangeMs = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
    ESP_LOGI(TAG, "Config imported and saved to NVS");
    return ESP_OK;
}

static int logsGetCallback(char* buf, size_t bufSize) {
    return snprintf(buf, bufSize,
        "{\"logs\":["
        "{\"t\":\"system\",\"m\":\"Wireless Audio 2.1 Master started\"},"
        "{\"t\":\"audio\",\"m\":\"DSP pipeline initialized\"},"
        "{\"t\":\"wifi\",\"m\":\"Wi-Fi %s mode active\"}"
        "]}",
        g_wifi_inited ? (g_staIpAddr[0] ? "STA" : "AP") : "off");
}

static int diagnosticsGetCallback(char* buf, size_t bufSize) {
    uint32_t freeHeap = esp_get_free_heap_size();
    uint32_t minHeap = esp_get_minimum_free_heap_size();
    esp_netif_t* sta = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    bool staConnected = false;
    if (sta) {
        esp_netif_ip_info_t ip_info;
        if (esp_netif_get_ip_info(sta, &ip_info) == ESP_OK && ip_info.ip.addr != 0)
            staConnected = true;
    }
    return snprintf(buf, bufSize,
        "{\"freeHeap\":%" PRIu32 ",\"minHeap\":%" PRIu32 ",\"uptimeMs\":%" PRIu32 ","
        "\"wifiConnected\":%s,\"satLeft\":\"%s\",\"satRight\":\"%s\","
        "\"jitterAvailable\":%" PRIu32 ",\"heartbeatsRx\":%" PRIu32 "}",
        freeHeap, minHeap, (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS),
        staConnected ? "true" : "false",
        g_leftOnline ? "online" : "offline",
        g_rightOnline ? "online" : "offline",
        g_jitter ? g_jitter->available() : 0,
        g_heartbeatsRx.load());
}

static int agentHealthCallback(char* buf, size_t bufSize) {
    uint32_t freeHeap = esp_get_free_heap_size();
    uint32_t minHeap = esp_get_minimum_free_heap_size();
    esp_netif_t* sta = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    bool staConnected = false;
    if (sta) {
        esp_netif_ip_info_t ip_info;
        if (esp_netif_get_ip_info(sta, &ip_info) == ESP_OK && ip_info.ip.addr != 0)
            staConnected = true;
    }
    esp_netif_t* ap = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
    bool apActive = ap != nullptr;
    return snprintf(buf, bufSize,
        "{\"ok\":true,\"uptimeMs\":%" PRIu32 ",\"freeHeap\":%" PRIu32 ","
        "\"minHeap\":%" PRIu32 ",\"wifiConnected\":%s,\"apActive\":%s,"
        "\"satLeft\":\"%s\",\"satRight\":\"%s\"}",
        (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS),
        freeHeap, minHeap,
        staConnected ? "true" : "false",
        apActive ? "true" : "false",
        g_leftOnline ? "online" : "offline",
        g_rightOnline ? "online" : "offline");
}

static int agentDiagnosticsCallback(char* buf, size_t bufSize) {
    uint32_t freeHeap = esp_get_free_heap_size();
    uint32_t minHeap = esp_get_minimum_free_heap_size();
    size_t freePsram = 0, totalPsram = 0;
#if CONFIG_SPIRAM
    freePsram = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    totalPsram = heap_caps_get_total_size(MALLOC_CAP_SPIRAM);
#endif
    int8_t leftRssi = -128, rightRssi = -128;
    uint32_t leftLastSeen = 0, rightLastSeen = 0;
    if (g_espnow) {
        const auto& satL = g_espnow->satellite(0);
        const auto& satR = g_espnow->satellite(1);
        leftRssi = satL.rssi;
        rightRssi = satR.rssi;
        leftLastSeen = g_leftOnline ? g_lastLeftSeenMs : 0;
        rightLastSeen = g_rightOnline ? g_lastRightSeenMs : 0;
    }
    return snprintf(buf, bufSize,
        "{\"uptimeMs\":%" PRIu32 ",\"freeHeap\":%" PRIu32 ",\"minHeap\":%" PRIu32 ","
        "\"freePsram\":%" PRIu32 ",\"totalPsram\":%" PRIu32 ","
        "\"satLeft\":\"%s\",\"satRight\":\"%s\","
        "\"leftSatMac\":\"%02X:%02X:%02X:%02X:%02X:%02X\","
        "\"rightSatMac\":\"%02X:%02X:%02X:%02X:%02X:%02X\","
        "\"leftRssi\":%d,\"rightRssi\":%d,"
        "\"leftLastSeenMs\":%" PRIu32 ",\"rightLastSeenMs\":%" PRIu32 ","
        "\"heartbeatsRx\":%" PRIu32 ",\"heartbeatsTx\":%" PRIu32 "}",
        (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS),
        (uint32_t)freeHeap, (uint32_t)minHeap, (uint32_t)freePsram, (uint32_t)totalPsram,
        g_leftOnline ? "online" : "offline",
        g_rightOnline ? "online" : "offline",
        g_cfg.leftSatMac.bytes[0], g_cfg.leftSatMac.bytes[1], g_cfg.leftSatMac.bytes[2],
        g_cfg.leftSatMac.bytes[3], g_cfg.leftSatMac.bytes[4], g_cfg.leftSatMac.bytes[5],
        g_cfg.rightSatMac.bytes[0], g_cfg.rightSatMac.bytes[1], g_cfg.rightSatMac.bytes[2],
        g_cfg.rightSatMac.bytes[3], g_cfg.rightSatMac.bytes[4], g_cfg.rightSatMac.bytes[5],
        leftRssi, rightRssi,
        leftLastSeen, rightLastSeen,
        g_heartbeatsRx.load(), g_heartbeatsTx.load());
}

static int agentPingCallback(char* buf, size_t bufSize) {
    return snprintf(buf, bufSize, "{\"pong\":true,\"uptimeMs\":%" PRIu32 "}",
                    (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS));
}

static constexpr size_t kMaxSessions = 4;
static constexpr uint32_t kSessionTtlMs = 30 * 60 * 1000;

struct Session {
    char token[65];
    uint32_t createdMs;
    bool active;
};

static Session g_sessions[kMaxSessions];
static char g_adminUsername[32] = "admin";
static char g_adminPasswordHash[65] = {0};
static bool g_adminSetupDone = false;

static void sha256Hex(const char* input, char* outputHex) {
    mbedtls_md_context_t ctx;
    mbedtls_md_init(&ctx);
    mbedtls_md_setup(&ctx, mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), 0);
    mbedtls_md_starts(&ctx);
    mbedtls_md_update(&ctx, (const uint8_t*)input, strlen(input));
    uint8_t hash[32];
    mbedtls_md_finish(&ctx, hash);
    mbedtls_md_free(&ctx);
    for (int i = 0; i < 32; i++)
        sprintf(outputHex + i * 2, "%02x", hash[i]);
    outputHex[64] = '\0';
}

static void cleanupExpiredSessions(uint32_t nowMs) {
    for (size_t i = 0; i < kMaxSessions; i++) {
        if (g_sessions[i].active && nowMs - g_sessions[i].createdMs > kSessionTtlMs)
            g_sessions[i].active = false;
    }
}

static int loginCallback(const char* username, const char* password,
                         char* tokenOut, size_t tokenOutSize) {
    if (!g_adminSetupDone) {
        if (strcmp(username, "admin") == 0 && strcmp(password, "admin") == 0) {
            char tokenBuf[65];
            audio21::Auth::newSessionToken(tokenBuf);
            cleanupExpiredSessions((uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS));
            for (size_t i = 0; i < kMaxSessions; i++) {
                if (!g_sessions[i].active) {
                    strcpy(g_sessions[i].token, tokenBuf);
                    g_sessions[i].createdMs = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
                    g_sessions[i].active = true;
                    strncpy(tokenOut, tokenBuf, tokenOutSize - 1);
                    tokenOut[tokenOutSize - 1] = '\0';
                    return (int)strlen(tokenOut);
                }
            }
        }
        return -1;
    }
    if (!audio21::Auth::checkPassword(password, g_adminPasswordHash, g_adminSalt))
        return -1;
    if (strcmp(username, g_adminUsername) != 0) return -1;
    cleanupExpiredSessions((uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS));
    for (size_t i = 0; i < kMaxSessions; i++) {
        if (!g_sessions[i].active) {
            char tokenBuf[65];
            audio21::Auth::newSessionToken(tokenBuf);
            strcpy(g_sessions[i].token, tokenBuf);
            g_sessions[i].createdMs = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
            g_sessions[i].active = true;
            strncpy(tokenOut, tokenBuf, tokenOutSize - 1);
            tokenOut[tokenOutSize - 1] = '\0';
            return (int)strlen(tokenOut);
        }
    }
    return -1;
}

static esp_err_t logoutCallback(const char* token) {
    for (size_t i = 0; i < kMaxSessions; i++) {
        if (g_sessions[i].active && strcmp(g_sessions[i].token, token) == 0) {
            g_sessions[i].active = false;
            return ESP_OK;
        }
    }
    return ESP_FAIL;
}

static esp_err_t adminSetupCallback(const char* username, const char* password) {
    strncpy(g_adminUsername, username, sizeof(g_adminUsername) - 1);
    g_adminUsername[sizeof(g_adminUsername) - 1] = '\0';
    audio21::Auth::hashPassword(password, g_adminPasswordHash, g_adminSalt);
    g_adminSetupDone = true;
    ESP_LOGI(TAG, "Admin setup done: user=%s", g_adminUsername);
    return ESP_OK;
}

static esp_err_t rebootCallback(void) {
    ESP_LOGW(TAG, "reboot requested via Web UI");
    esp_restart();
    return ESP_OK;
}

static esp_err_t factoryResetCallback(void) {
    ESP_LOGW(TAG, "factory reset requested via Web UI");
    esp_err_t ret = g_nvsConfig->erase();
    if (ret == ESP_OK) {
        g_cfg = NodeConfig();
        g_volumePercent = g_cfg.masterVolume;
        g_crossoverHz = g_cfg.crossoverHz;
        g_pipeline.setVolume(g_cfg.masterVolume);
        g_pipeline.setCrossoverHz(g_cfg.crossoverHz);
    }
    return ret;
}

static esp_err_t otaUpdateCallback(const char* url) {
    ESP_LOGW(TAG, "OTA update requested via Web UI: %s", url);
    return ota_update_start(url);
}

static esp_err_t otaUpdateFileCallback(const uint8_t* data, size_t size,
                                       const char* signatureHex) {
    if (g_cfg.otaPublicKey[0] != '\0') {
        if (signatureHex == nullptr || strlen(signatureHex) != 64) {
            ESP_LOGE(TAG, "OTA signature required but not provided");
            return ESP_ERR_INVALID_ARG;
        }
        uint8_t hmacKey[32];
        size_t keyLen = 0;
        for (size_t i = 0; i < 32 && g_cfg.otaPublicKey[i * 2] != '\0'; i++) {
            unsigned int byte;
            if (sscanf(g_cfg.otaPublicKey + i * 2, "%02x", &byte) != 1)
                return ESP_ERR_INVALID_ARG;
            hmacKey[i] = (uint8_t)byte;
            keyLen++;
        }
        uint8_t signature[32];
        for (size_t i = 0; i < 32; i++) {
            unsigned int byte;
            if (sscanf(signatureHex + i * 2, "%02x", &byte) != 1)
                return ESP_ERR_INVALID_ARG;
            signature[i] = (uint8_t)byte;
        }
        unsigned char computed[32];
        size_t computed_len = 0;
        mbedtls_svc_key_id_t key = MBEDTLS_SVC_KEY_ID_INIT;
        psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
        psa_set_key_usage_flags(&attributes, PSA_KEY_USAGE_SIGN_MESSAGE | PSA_KEY_USAGE_VERIFY_MESSAGE);
        psa_set_key_algorithm(&attributes, PSA_ALG_HMAC(PSA_ALG_SHA_256));
        psa_set_key_type(&attributes, PSA_KEY_TYPE_HMAC);
        psa_status_t status = psa_import_key(&attributes, hmacKey, keyLen, &key);
        if (status != PSA_SUCCESS) {
            ESP_LOGE(TAG, "Failed to import HMAC key: %d", (int)status);
            return ESP_ERR_INVALID_ARG;
        }
        status = psa_mac_compute(key, PSA_ALG_HMAC(PSA_ALG_SHA_256),
                                 data, size,
                                 computed, sizeof(computed), &computed_len);
        psa_destroy_key(key);
        if (status != PSA_SUCCESS || computed_len != 32) {
            ESP_LOGE(TAG, "HMAC computation failed: %d", (int)status);
            return ESP_ERR_INVALID_ARG;
        }
        int diff = 0;
        for (size_t i = 0; i < 32; i++) diff |= computed[i] ^ signature[i];
        if (diff != 0) {
            ESP_LOGE(TAG, "OTA signature verification failed");
            return ESP_ERR_INVALID_ARG;
        }
        ESP_LOGI(TAG, "OTA signature verified successfully");
    }
    const esp_partition_t* ota_partition = esp_ota_get_next_update_partition(nullptr);
    if (!ota_partition) {
        ESP_LOGE(TAG, "No OTA partition found");
        return ESP_ERR_NOT_FOUND;
    }
    esp_ota_handle_t ota_handle;
    esp_err_t ret = esp_ota_begin(ota_partition, OTA_SIZE_UNKNOWN, &ota_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "esp_ota_begin failed: %s", esp_err_to_name(ret));
        return ret;
    }
    ret = esp_ota_write(ota_handle, data, size);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "esp_ota_write failed: %s", esp_err_to_name(ret));
        esp_ota_abort(ota_handle);
        return ret;
    }
    ret = esp_ota_end(ota_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "esp_ota_end failed: %s", esp_err_to_name(ret));
        return ret;
    }
    ret = esp_ota_set_boot_partition(ota_partition);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "esp_ota_set_boot_partition failed: %s", esp_err_to_name(ret));
        return ret;
    }
    ESP_LOGI(TAG, "OTA update from file succeeded, partition=%s, size=%zu",
             ota_partition->label, size);
    return ESP_OK;
}

static const char* getCsrfTokenCallback(void) {
    return web_server_get_csrf_token();
}

static bool validateCsrfTokenCallback(const char* token) {
    return web_server_validate_csrf_token(token);
}

// UDP audio handler
static void flushTxBatch();

class UdpAudioHandler : public UdpAudioRxCallback {
public:
    void onPcm(const int16_t* data, size_t nSamplesPerChannel) override {
        for (size_t i = 0; i < nSamplesPerChannel; i++) {
            int16_t l = data[i * 2];
            int16_t r = data[i * 2 + 1];
            PipelineOutput out = g_pipeline.process(l, r);
            int16_t subSample = static_cast<int16_t>(out.sub * 32767.0f);
            subSample = g_delaySub->process(subSample);
            if (g_jitter) g_jitter->push(&subSample, 1);
            int16_t leftSample = static_cast<int16_t>(out.left * 32767.0f);
            int16_t rightSample = static_cast<int16_t>(out.right * 32767.0f);
            g_txLeft[g_txCount.load()] = g_delayLeft->process(leftSample);
            g_txRight[g_txCount.load()] = g_delayRight->process(rightSample);
            g_txCount.fetch_add(1);
            if (g_txCount.load() >= kBatchSamples)
                flushTxBatch();
        }
    }
};

static UdpAudioHandler g_udpHandler;

class EspNowMasterRxCallback : public EspNowRxCallback {
public:
    void onPacket(const uint8_t* srcMac, const uint8_t* data, size_t len) override {
        if (len < sizeof(AudioPacketHeader)) return;
        AudioPacketHeader hdr;
        memcpy(&hdr, data, sizeof(AudioPacketHeader));
        if (hdr.magic != 0x2151) return;

        bool leftMacSet = memcmp(g_cfg.leftSatMac.bytes, "\0\0\0\0\0\0", 6) != 0;
        bool rightMacSet = memcmp(g_cfg.rightSatMac.bytes, "\0\0\0\0\0\0", 6) != 0;
        bool isLeft = leftMacSet && memcmp(srcMac, g_cfg.leftSatMac.bytes, 6) == 0;
        bool isRight = rightMacSet && memcmp(srcMac, g_cfg.rightSatMac.bytes, 6) == 0;

        int16_t seqDiff = 0;
        bool& hasSeq = isLeft ? g_hasLeftSeq : g_hasRightSeq;
        uint16_t& lastSeq = isLeft ? g_lastLeftSeq : g_lastRightSeq;
        if (hasSeq) {
            seqDiff = (int16_t)(hdr.packetId - lastSeq);
            if (seqDiff <= 0) return;
        }
        lastSeq = hdr.packetId;
        hasSeq = true;

        uint32_t nowMs = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
        g_heartbeatsRx++;

        if (isLeft) {
            if (!g_leftOnline) {
                g_leftOnline = true;
                ESP_LOGI(TAG, "satellite left online");
                char sse[128];
                snprintf(sse, sizeof(sse), "{\"left\":\"online\",\"right\":\"%s\"}",
                         g_rightOnline ? "online" : "offline");
                g_webServer->sseBroadcast("satellite", sse);
            }
            g_lastLeftSeenMs = nowMs;
        } else if (isRight) {
            if (!g_rightOnline) {
                g_rightOnline = true;
                ESP_LOGI(TAG, "satellite right online");
                char sse[128];
                snprintf(sse, sizeof(sse), "{\"left\":\"%s\",\"right\":\"online\"}",
                         g_leftOnline ? "online" : "offline");
                g_webServer->sseBroadcast("satellite", sse);
            }
            g_lastRightSeenMs = nowMs;
        }
    }
};

static EspNowMasterRxCallback g_espnowMasterRxCb;

static void flushTxBatch() {
    size_t txCount = g_txCount.exchange(0);
    if (txCount == 0) return;
    uint8_t buf[16 + 234];
    AudioPacketHeader hdr = {};
    hdr.magic = 0x2151;
    hdr.protocolVersion = 1;
    hdr.packetId = g_txPacketId++;
    hdr.timestampMs = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
    hdr.channel = 0x01;
    hdr.sampleFormat = 0x00;
    hdr.payloadLength = (uint16_t)(txCount * sizeof(int16_t));
    size_t n = sizeof(hdr) + hdr.payloadLength;
    memcpy(buf, &hdr, sizeof(hdr));
    memcpy(buf + sizeof(hdr), g_txLeft, hdr.payloadLength);

    bool hasLeft = memcmp(g_cfg.leftSatMac.bytes, "\0\0\0\0\0\0", 6) != 0;
    if (hasLeft) {
        g_espnow->sendUnicast(g_cfg.leftSatMac.bytes, buf, n);
    } else {
        g_espnow->sendBroadcast(buf, n);
    }

    hdr.magic = 0x2151;
    hdr.channel = 0x02;
    hdr.packetId = g_txPacketId++;
    n = sizeof(hdr) + hdr.payloadLength;
    memcpy(buf, &hdr, sizeof(hdr));
    memcpy(buf + sizeof(hdr), g_txRight, hdr.payloadLength);

    bool hasRight = memcmp(g_cfg.rightSatMac.bytes, "\0\0\0\0\0\0", 6) != 0;
    if (hasRight) {
        g_espnow->sendUnicast(g_cfg.rightSatMac.bytes, buf, n);
    } else {
        g_espnow->sendBroadcast(buf, n);
    }
    g_txPackets += 2;
}

static void audioOutTick(uint32_t samplesBudget) {
    if (!g_i2sOn) return;
    int16_t buf[128];
    while (samplesBudget > 0) {
        size_t chunk = samplesBudget > 128 ? 128 : samplesBudget;
        for (size_t i = 0; i < chunk; i++) {
            int16_t s = 0;
            if (g_jitter && g_jitter->pop(s))
                s = g_delaySub->process(s);
            buf[i] = s;
        }
        g_i2sOut->write(buf, chunk, 100);
        samplesBudget -= chunk;
    }
}

static void wifi_scan_and_log(void) {
    uint16_t ap_count = 0;
    esp_err_t ret = esp_wifi_scan_get_ap_num(&ap_count);
    if (ret != ESP_OK || ap_count == 0) {
        ESP_LOGI(TAG, "Wi-Fi scan: no APs found");
        return;
    }
    wifi_ap_record_t ap_list[8];
    uint16_t count = ap_count > 8 ? 8 : ap_count;
    ret = esp_wifi_scan_get_ap_records(&count, ap_list);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Wi-Fi scan get_ap_records failed: %s", esp_err_to_name(ret));
        return;
    }
    ESP_LOGI(TAG, "Wi-Fi scan found %u APs:", ap_count);
    for (uint16_t i = 0; i < count; i++) {
        const char *auth_str;
        switch (ap_list[i].authmode) {
            case WIFI_AUTH_OPEN:          auth_str = "OPEN"; break;
            case WIFI_AUTH_WEP:           auth_str = "WEP"; break;
            case WIFI_AUTH_WPA_PSK:       auth_str = "WPA-PSK"; break;
            case WIFI_AUTH_WPA2_PSK:      auth_str = "WPA2-PSK"; break;
            case WIFI_AUTH_WPA_WPA2_PSK:  auth_str = "WPA/WPA2-PSK"; break;
            case WIFI_AUTH_WPA3_PSK:      auth_str = "WPA3-PSK"; break;
            case WIFI_AUTH_WPA2_WPA3_PSK: auth_str = "WPA2/WPA3-PSK"; break;
            default:                      auth_str = "UNKNOWN"; break;
        }
        ESP_LOGI(TAG, "  [%u] %-32s RSSI=%-4d ch=%-3d auth=%-16s",
                 i, ap_list[i].ssid, ap_list[i].rssi, ap_list[i].primary, auth_str);
    }
}

static const audio21::WebServerCallbacks g_webCallbacks = {
    .getStatus = [](char* buf, size_t bufSize) -> int {
        return snprintf(buf, bufSize, "{\"volume\":%d,\"crossover\":%d,\"mute\":%s}",
                        g_volumePercent, g_crossoverHz, g_cfg.mute ? "true" : "false");
    },
    .setVolume = [](int volume) -> esp_err_t {
        g_volumePercent = volume;
        g_pipeline.setVolume(volume);
        return ESP_OK;
    },
    .getVolume = []() -> int { return g_volumePercent; },
    .setCrossoverHz = [](int hz) -> esp_err_t {
        g_crossoverHz = hz;
        g_pipeline.setCrossoverHz(hz);
        return ESP_OK;
    },
    .getCrossoverHz = []() -> int { return g_crossoverHz; },
    .setMute = [](bool mute) -> esp_err_t {
        g_cfg.mute = mute;
        g_pipeline.setMute(mute);
        return ESP_OK;
    },
    .getMute = []() -> bool { return g_cfg.mute; },
    .setTone = [](float bass, float treble) -> esp_err_t {
        g_pipeline.setTone(bass, treble);
        return ESP_OK;
    },
    .getTone = [](float* bass, float* treble) {
        *bass = 0.0f; *treble = 0.0f;
    },
    .setChannelVolumes = [](int left, int right, int sub) -> esp_err_t {
        g_pipeline.setChannelVolumes(left, right, sub);
        return ESP_OK;
    },
    .getChannelVolumes = [](int* left, int* right, int* sub) {
        *left = g_cfg.leftVolume; *right = g_cfg.rightVolume; *sub = g_cfg.subVolume;
    },
    .setDelay = [](const char* channel, int delayMs) -> esp_err_t {
        return ESP_OK;
    },
    .getDelay = [](const char* channel) -> int { return 0; },
    .wifiScan = [](char* buf, size_t bufSize) -> int {
        wifi_scan_and_log();
        return snprintf(buf, bufSize, "{\"ok\":true}");
    },
    .wifiSetMode = [](const char* mode) -> esp_err_t { return ESP_OK; },
    .wifiSetApPassword = [](const char* pwd) -> esp_err_t { return ESP_OK; },
    .setHostname = [](const char* hostname) -> esp_err_t {
        strncpy(g_cfg.hostname, hostname, sizeof(g_cfg.hostname) - 1);
        g_cfg.hostname[sizeof(g_cfg.hostname) - 1] = '\0';
        return ESP_OK;
    },
    .netInternetStatus = netInternetStatusCallback,
    .netInternetCheck = netInternetCheckCallback,
    .configExport = configExportCallback,
    .configImport = configImportCallback,
    .logsGet = logsGetCallback,
    .diagnosticsGet = diagnosticsGetCallback,
    .agentHealth = agentHealthCallback,
    .agentDiagnostics = agentDiagnosticsCallback,
    .agentPing = agentPingCallback,
    .reboot = rebootCallback,
    .factoryReset = factoryResetCallback,
    .otaUpdate = otaUpdateCallback,
    .otaUpdateFile = otaUpdateFileCallback,
    .getWifiConfig = [](char* buf, size_t bufSize) -> int {
        return snprintf(buf, bufSize, "{\"mode\":%d,\"ssid\":\"%s\"}",
                        (int)g_cfg.wifiMode, g_cfg.wifiSsid);
    },
    .setWifiConfig = [](const char* mode,
                        const char* apSsid,
                        const char* apPassword,
                        const char* staSsid,
                        const char* staPassword,
                        const char* staDhcp,
                        const char* staIp,
                        const char* staGateway,
                        const char* staNetmask,
                        const char* staDns) -> esp_err_t { return ESP_OK; },
    .getCsrfToken = getCsrfTokenCallback,
    .validateCsrfToken = validateCsrfTokenCallback,
    .login = loginCallback,
    .logout = logoutCallback,
    .adminSetup = adminSetupCallback,
};

void nvsSaveTick(uint32_t nowMs) {
    if (!g_nvsDirty) return;
    if (!g_nvsCritical && nowMs - g_nvsLastChangeMs < kNvsSaveDebounceMs)
        return;
    if (g_nvsConfig && g_nvsConfig->save(g_cfg) == ESP_OK) {
        g_nvsDirty = false;
        g_nvsCritical = false;
    }
}

void consoleTick(void) {}

void master_init(audio21::platform::ITime* time,
                 audio21::platform::INvs* nvs,
                 audio21::platform::IEspNow* espnow,
                 audio21::platform::IUdp* udp,
                 audio21::platform::II2s* i2s,
                 audio21::platform::IWeb* web) {
    (void)time; (void)nvs; (void)udp; (void)i2s; (void)web;

    esp_err_t ret = g_nvsConfig->init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "NVS config init failed: %s", esp_err_to_name(ret));
        return;
    }
    ret = g_nvsConfig->load(g_cfg);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Using default config (no saved config in NVS)");
        g_cfg = NodeConfig();
    }
    g_volumePercent = g_cfg.masterVolume;
    g_crossoverHz = g_cfg.crossoverHz;

    int16_t* jitterBufPsram = (int16_t*)heap_caps_malloc(
        (kJitterTargetMs * kSampleRate) / 1000 * sizeof(int16_t),
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    int16_t* delayLeftBufPsram = (int16_t*)heap_caps_malloc(
        200 * kSampleRate / 1000 * sizeof(int16_t),
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    int16_t* delayRightBufPsram = (int16_t*)heap_caps_malloc(
        200 * kSampleRate / 1000 * sizeof(int16_t),
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    int16_t* delaySubBufPsram = (int16_t*)heap_caps_malloc(
        kDelaySubMs * kSampleRate / 1000 * sizeof(int16_t),
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);

    g_delaySub = std::make_unique<DelayLine>(kDelaySubMs, kSampleRate, delaySubBufPsram);
    g_delayLeft = std::make_unique<DelayLine>(200, kSampleRate, delayLeftBufPsram);
    g_delayRight = std::make_unique<DelayLine>(200, kSampleRate, delayRightBufPsram);
    g_jitter = std::make_unique<JitterBuffer>(
        (kJitterTargetMs * kSampleRate) / 1000,
        jitterBufPsram ? [](size_t samples) -> int16_t* {
            return static_cast<int16_t*>(heap_caps_malloc(samples, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
        } : nullptr);

    ESP_LOGI(TAG, "Wireless Audio 2.1 Master (ESP-IDF) starting...");
    ESP_LOGI(TAG, "Chip: ESP32-S3, FreeRTOS heap: %" PRIu32 " bytes", esp_get_free_heap_size());

    g_pipeline.configure((float)kSampleRate);
    g_pipeline.setCrossoverHz(g_cfg.crossoverHz);
    g_pipeline.setVolume(g_cfg.masterVolume);
    g_pipeline.setMute(g_cfg.mute);
    g_pipeline.setTone(0.0f, 0.0f);
    g_pipeline.setChannelVolumes(g_cfg.leftVolume, g_cfg.rightVolume, g_cfg.subVolume);
    g_pipeline.reset();

    wifi_init();
    initAdminSalt();

    g_espnow = std::make_unique<EspNowTransport>();
    ret = g_espnow->init(false);
    if (ret == ESP_OK) {
        g_espnow->setRxCallback(&g_espnowMasterRxCb);
        ESP_LOGI(TAG, "ESP-NOW transport initialized");
    }

    audio21::I2sOutputPins i2sPins = {(int)g_cfg.i2sBck, (int)g_cfg.i2sWs, (int)g_cfg.i2sDataOut};
    g_i2sOut = std::make_unique<audio21::I2sOutput>();
    ret = g_i2sOut->init(i2sPins, kSampleRate, true);
    if (ret == ESP_OK) {
        g_i2sOn = true;
        ESP_LOGI(TAG, "I2S output initialized");
    }

    esp_err_t netif_ret = esp_netif_init();
    if (netif_ret == ESP_OK || netif_ret == ESP_ERR_INVALID_STATE) {
        g_udpAudio = std::make_unique<UdpAudio>();
        ret = g_udpAudio->init(kUdpAudioPort,
                               g_cfg.udpAuthKey[0] ? g_cfg.udpAuthKey : nullptr);
        if (ret == ESP_OK)
            ESP_LOGI(TAG, "UDP audio listener on port %u", (unsigned int)kUdpAudioPort);
    }

    g_webServer = std::make_unique<WebServer>();
    g_webServer->setCallbacks(&g_webCallbacks);
    if (netif_ret == ESP_OK || netif_ret == ESP_ERR_INVALID_STATE) {
        ret = g_webServer->init(80);
        if (ret == ESP_OK)
            ESP_LOGI(TAG, "Web server started on port 80");
    }

    ESP_LOGI(TAG, "setup complete, entering main loop");
}

void master_loop(void) {
    if (!g_wifi_reconfiguring.load()) {
        g_udpAudio->receive(1, &g_udpHandler);
        if (g_txCount.load() >= kBatchSamples)
            flushTxBatch();
    }

    uint32_t nowMs = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
    static uint32_t audioOutLastMs = 0;
    uint32_t elapsed = nowMs - audioOutLastMs;
    if (elapsed > 100) elapsed = 100;
    audioOutLastMs = nowMs;
    uint32_t samplesBudget = elapsed * kSampleRate / 1000u;
    audioOutTick(samplesBudget);

    static uint32_t loopCounter = 0;
    loopCounter++;
    if (loopCounter % 500 == 0) {
        ESP_LOGI(TAG, "loop: heap=%" PRIu32 " bytes, counter=%" PRIu32 ", tx_packets=%" PRIu32,
                 esp_get_free_heap_size(), loopCounter, g_txPackets);
        uint32_t nowMs2 = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
        if (g_leftOnline && nowMs2 - g_lastLeftSeenMs > kSatelliteTimeoutLocalMs) {
            g_leftOnline = false;
            ESP_LOGW(TAG, "satellite left offline");
            char sse[128];
            snprintf(sse, sizeof(sse), "{\"left\":\"offline\",\"right\":\"%s\"}",
                     g_rightOnline ? "online" : "offline");
            g_webServer->sseBroadcast("satellite", sse);
        }
        if (g_rightOnline && nowMs2 - g_lastRightSeenMs > kSatelliteTimeoutLocalMs) {
            g_rightOnline = false;
            ESP_LOGW(TAG, "satellite right offline");
            char sse[128];
            snprintf(sse, sizeof(sse), "{\"left\":\"%s\",\"right\":\"offline\"}",
                     g_leftOnline ? "online" : "offline");
            g_webServer->sseBroadcast("satellite", sse);
        }
    }

    if (nowMs - g_lastDiscoveryMs >= kDiscoveryIntervalMs) {
        g_lastDiscoveryMs = nowMs;
        uint8_t buf[16];
        AudioPacketHeader hdr = {};
        hdr.magic = 0x2151;
        hdr.protocolVersion = 1;
        hdr.packetId = 0;
        hdr.timestampMs = nowMs;
        hdr.channel = 0x00;
        hdr.sampleFormat = 0x00;
        hdr.payloadLength = 0;
        memcpy(buf, &hdr, sizeof(hdr));
        g_espnow->sendBroadcast(buf, sizeof(AudioPacketHeader));
        g_heartbeatsTx++;
    }

    if (g_sta_connecting && g_staIpAddr[0] == '\0' &&
        nowMs - g_sta_connect_start_ms > kStaConnectTimeoutMs) {
        g_sta_connecting = false;
        g_cfg.wifiMode = audio21::WifiMode::ApDirect;
        g_nvsDirty = true;
        g_nvsLastChangeMs = nowMs;
        ESP_LOGW(TAG, "STA connect timeout — falling back to AP mode");
        wifi_reconfigure();
    }

    nvsSaveTick(nowMs);
    consoleTick();
}

void master_deinit(void) {
    g_espnow.reset();
    g_i2sOut.reset();
    g_udpAudio.reset();
    g_webServer.reset();
    g_jitter.reset();
    g_delaySub.reset();
    g_delayLeft.reset();
    g_delayRight.reset();
}

#pragma GCC diagnostic pop
