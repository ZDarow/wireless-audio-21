// nvs_config.cpp — реализация хранения конфигурации в NVS (C API).
#include "nvs_config.h"
#include "esp_log.h"
#include <string.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"

namespace audio21 {

static const char *TAG = "nvs_config";

NvsConfig::~NvsConfig()
{
    if (m_initialized && m_handle != 0) {
        nvs_close(m_handle);
        m_handle = 0;
    }
}

esp_err_t NvsConfig::init()
{
    if (m_initialized) {
        return ESP_OK;
    }

    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS needs erase, erasing...");
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "nvs_flash_init failed: %s", esp_err_to_name(ret));
        return ret;
    }

    ret = nvs_open(kConfigNamespace, NVS_READWRITE, &m_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "nvs_open failed: %s", esp_err_to_name(ret));
        m_handle = 0;
        return ret;
    }

    m_initialized = true;
    ESP_LOGI(TAG, "NVS config initialized, namespace='%s'", kConfigNamespace);
    return ESP_OK;
}

esp_err_t NvsConfig::load(NodeConfig& cfg)
{
    if (!m_initialized || m_handle == 0) {
        return ESP_ERR_INVALID_STATE;
    }

    // Читаем версию
    uint32_t storedVersion = 0;
    esp_err_t ret = nvs_get_u32(m_handle, kKeyVersion, &storedVersion);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "No config found in NVS, using defaults (%s)", esp_err_to_name(ret));
        return ESP_ERR_NOT_FOUND;
    }

    if (storedVersion != kConfigVersion) {
        ESP_LOGW(TAG, "Config version mismatch: stored=%" PRIu32 " current=%" PRIu32 ", using defaults",
                 storedVersion, kConfigVersion);
        return ESP_ERR_NOT_FOUND;
    }

    // Читаем все поля
    int32_t vol = 100;
    ret = nvs_get_i32(m_handle, kKeyVolume, &vol);
    if (ret == ESP_OK) {
        cfg.masterVolume = (int)vol;
        if (cfg.masterVolume < 0 || cfg.masterVolume > 100) cfg.masterVolume = 100;
    }

    int32_t xover = 90;
    ret = nvs_get_i32(m_handle, kKeyCrossoverHz, &xover);
    if (ret == ESP_OK) {
        cfg.crossoverHz = (int)xover;
        if (cfg.crossoverHz < 40 || cfg.crossoverHz > 500) cfg.crossoverHz = 90;
    }

    size_t len = sizeof(cfg.wifiSsid);
    ret = nvs_get_str(m_handle, kKeyWifiSsid, cfg.wifiSsid, &len);
    if (ret != ESP_OK) cfg.wifiSsid[0] = '\0';

    len = sizeof(cfg.wifiPassword);
    ret = nvs_get_str(m_handle, kKeyWifiPassword, cfg.wifiPassword, &len);
    if (ret != ESP_OK) cfg.wifiPassword[0] = '\0';

    len = sizeof(cfg.wifiApSsid);
    ret = nvs_get_str(m_handle, kKeyWifiApSsid, cfg.wifiApSsid, &len);
    if (ret != ESP_OK) {
        strncpy(cfg.wifiApSsid, "Audio21-Master", sizeof(cfg.wifiApSsid) - 1);
        cfg.wifiApSsid[sizeof(cfg.wifiApSsid) - 1] = '\0';
    }

    len = sizeof(cfg.wifiApPassword);
    ret = nvs_get_str(m_handle, kKeyWifiApPassword, cfg.wifiApPassword, &len);
    if (ret != ESP_OK) {
        // Пустой пароль — пользователь должен задать свой через captive портал / Web UI
        cfg.wifiApPassword[0] = '\0';
    }

    len = sizeof(cfg.hostname);
    ret = nvs_get_str(m_handle, kKeyHostname, cfg.hostname, &len);
    if (ret != ESP_OK) {
        strncpy(cfg.hostname, "audio-master", sizeof(cfg.hostname) - 1);
        cfg.hostname[sizeof(cfg.hostname) - 1] = '\0';
    }

    uint8_t ntpEnabled = 1;
    ret = nvs_get_u8(m_handle, kKeyNtpEnabled, &ntpEnabled);
    cfg.ntpEnabled = ntpEnabled;

    len = sizeof(cfg.ntpServer);
    ret = nvs_get_str(m_handle, kKeyNtpServer, cfg.ntpServer, &len);
    if (ret != ESP_OK) {
        strncpy(cfg.ntpServer, "pool.ntp.org", sizeof(cfg.ntpServer) - 1);
        cfg.ntpServer[sizeof(cfg.ntpServer) - 1] = '\0';
    }

    len = sizeof(cfg.timezone);
    ret = nvs_get_str(m_handle, kKeyTimezone, cfg.timezone, &len);
    if (ret != ESP_OK) strcpy(cfg.timezone, "UTC-3");

    len = sizeof(cfg.udpAuthKey);
    ret = nvs_get_str(m_handle, kKeyUdpAuthKey, cfg.udpAuthKey, &len);
    if (ret != ESP_OK) {
        // Оставляем дефолтное значение из структуры NodeConfig
    }

    len = sizeof(cfg.espnowPmk);
    ret = nvs_get_str(m_handle, kKeyEspNowPmk, cfg.espnowPmk, &len);
    if (ret != ESP_OK) {
        // Оставляем дефолтное значение из структуры NodeConfig
    }

    len = sizeof(cfg.espnowLmk);
    ret = nvs_get_str(m_handle, kKeyEspNowLmk, cfg.espnowLmk, &len);
    if (ret != ESP_OK) {
        // Оставляем дефолтное значение из структуры NodeConfig
    }

    // Читаем per-device админ-соль для PBKDF2
    len = sizeof(cfg.adminSalt);
    ret = nvs_get_str(m_handle, kKeyAdminSalt, cfg.adminSalt, &len);
    if (ret != ESP_OK) {
        // Соль не найдена — будет сгенерирована при первом вызове initAdminSalt()
        cfg.adminSalt[0] = '\0';
    }

    // Читаем админ-соль для PBKDF2
    len = sizeof(cfg.adminSalt);
    ret = nvs_get_str(m_handle, kKeyAdminSalt, cfg.adminSalt, &len);
    if (ret != ESP_OK) {
        // Соль не найдена — будет сгенерирована при первом вызове initAdminSalt()
        cfg.adminSalt[0] = '\0';
    }

    // Читаем настройки администратора (персистентность состояния безопасности)
    len = sizeof(cfg.adminUsername);
    ret = nvs_get_str(m_handle, kKeyAdminUsername, cfg.adminUsername, &len);
    if (ret != ESP_OK) {
        strncpy(cfg.adminUsername, "admin", sizeof(cfg.adminUsername) - 1);
        cfg.adminUsername[sizeof(cfg.adminUsername) - 1] = '\0';
    }

    len = sizeof(cfg.adminPasswordHash);
    ret = nvs_get_str(m_handle, kKeyAdminPasswordHash, cfg.adminPasswordHash, &len);
    if (ret != ESP_OK) {
        cfg.adminPasswordHash[0] = '\0';
    }

    uint8_t authEnabled = 0;
    ret = nvs_get_u8(m_handle, kKeyAuthEnabled, &authEnabled);
    cfg.authEnabled = authEnabled ? true : false;

    uint8_t forcedPw = 1;
    ret = nvs_get_u8(m_handle, kKeyForcedPasswordChange, &forcedPw);
    cfg.forcedPasswordChange = forcedPw ? true : false;

    uint8_t setupDone = 0;
    ret = nvs_get_u8(m_handle, kKeyAdminSetupDone, &setupDone);
    cfg.adminSetupDone = setupDone ? true : false;

    ESP_LOGI(TAG, "Config loaded from NVS: masterVolume=%d%%, crossover=%d Hz, adminSetupDone=%d",
             cfg.masterVolume, cfg.crossoverHz, cfg.adminSetupDone ? 1 : 0);
    return ESP_OK;
}

esp_err_t NvsConfig::save(const NodeConfig& cfg)
{
    if (!m_initialized || m_handle == 0) {
        return ESP_ERR_INVALID_STATE;
    }

    // Дебаунс: не сохранять чаще 1 раза в 5 секунд, чтобы не изнашивать flash
    static TickType_t lastSaveTick = 0;
    TickType_t now = xTaskGetTickCount();
    if (now - lastSaveTick < pdMS_TO_TICKS(5000)) {
        ESP_LOGD(TAG, "Save debounced, skipping");
        return ESP_OK;
    }
    lastSaveTick = now;

    esp_err_t ret;

    ret = nvs_set_u32(m_handle, kKeyVersion, cfg.version);
    if (ret != ESP_OK) return ret;

    ret = nvs_set_i32(m_handle, kKeyVolume, cfg.masterVolume);
    if (ret != ESP_OK) return ret;

    ret = nvs_set_i32(m_handle, kKeyCrossoverHz, cfg.crossoverHz);
    if (ret != ESP_OK) return ret;

    ret = nvs_set_str(m_handle, kKeyWifiSsid, cfg.wifiSsid);
    if (ret != ESP_OK) return ret;

    ret = nvs_set_str(m_handle, kKeyWifiPassword, cfg.wifiPassword);
    if (ret != ESP_OK) return ret;

    ret = nvs_set_str(m_handle, kKeyWifiApSsid, cfg.wifiApSsid);
    if (ret != ESP_OK) return ret;

    ret = nvs_set_str(m_handle, kKeyWifiApPassword, cfg.wifiApPassword);
    if (ret != ESP_OK) return ret;

    ret = nvs_set_str(m_handle, kKeyHostname, cfg.hostname);
    if (ret != ESP_OK) return ret;

    ret = nvs_set_u8(m_handle, kKeyNtpEnabled, cfg.ntpEnabled ? 1 : 0);
    if (ret != ESP_OK) return ret;

    ret = nvs_set_str(m_handle, kKeyNtpServer, cfg.ntpServer);
    if (ret != ESP_OK) return ret;

    ret = nvs_set_str(m_handle, kKeyTimezone, cfg.timezone);
    if (ret != ESP_OK) return ret;

    ret = nvs_set_str(m_handle, kKeyUdpAuthKey, cfg.udpAuthKey);
    if (ret != ESP_OK) return ret;

    ret = nvs_set_str(m_handle, kKeyEspNowPmk, cfg.espnowPmk);
    if (ret != ESP_OK) return ret;

    ret = nvs_set_str(m_handle, kKeyEspNowLmk, cfg.espnowLmk);
    if (ret != ESP_OK) return ret;

    // Сохраняем per-device админ-соль для PBKDF2
    if (cfg.adminSalt[0] != '\0') {
        ret = nvs_set_str(m_handle, kKeyAdminSalt, cfg.adminSalt);
        if (ret != ESP_OK) return ret;
    }

    // Сохраняем настройки администратора (персистентность состояния безопасности)
    ret = nvs_set_str(m_handle, kKeyAdminUsername, cfg.adminUsername);
    if (ret != ESP_OK) return ret;

    ret = nvs_set_str(m_handle, kKeyAdminPasswordHash, cfg.adminPasswordHash);
    if (ret != ESP_OK) return ret;

    ret = nvs_set_u8(m_handle, kKeyAuthEnabled, cfg.authEnabled ? 1 : 0);
    if (ret != ESP_OK) return ret;

    ret = nvs_set_u8(m_handle, kKeyForcedPasswordChange, cfg.forcedPasswordChange ? 1 : 0);
    if (ret != ESP_OK) return ret;

    ret = nvs_set_u8(m_handle, kKeyAdminSetupDone, cfg.adminSetupDone ? 1 : 0);
    if (ret != ESP_OK) return ret;

    ret = nvs_commit(m_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "nvs_commit failed: %s", esp_err_to_name(ret));
        return ret;
    }

    ESP_LOGI(TAG, "Config saved to NVS: masterVolume=%d%%, crossover=%d Hz, adminSetupDone=%d",
             cfg.masterVolume, cfg.crossoverHz, cfg.adminSetupDone ? 1 : 0);
    return ESP_OK;
}

esp_err_t NvsConfig::erase()
{
    if (!m_initialized || m_handle == 0) {
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t ret = nvs_erase_all(m_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "nvs_erase_all failed: %s", esp_err_to_name(ret));
        return ret;
    }

    ret = nvs_commit(m_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "nvs_commit failed after erase: %s", esp_err_to_name(ret));
        return ret;
    }

    ESP_LOGI(TAG, "NVS config erased (factory reset)");
    return ESP_OK;
}

} // namespace audio21
