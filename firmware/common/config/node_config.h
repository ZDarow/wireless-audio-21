// node_config.h — структуры конфигурации узла и дефолты.
// Header-only. Загружает значения из сгенерированного generated_config.h,
// если он есть, иначе использует дефолты.
#pragma once

#include <cstdio>
#include <cstring>
#include <stdint.h>

// strlcpy — BSD-расширение, не стандарт C++. ESP-IDF (ESP32) предоставляет
// его в libc, но на хосте (g++ для тестов) может отсутствовать. Shim для
// переносимости (P12/P13).
#if !defined(ESP_PLATFORM)
static inline size_t strlcpy(char* dst, const char* src, size_t size) {
    size_t i;
    for (i = 0; i + 1 < size && src[i] != '\0'; i++)
        dst[i] = src[i];
    if (i < size) dst[i] = '\0';
    while (src[i] != '\0') i++;
    return i;
}
#endif

#ifdef GENERATED_CONFIG_H
#include "generated_config.h"
#endif

#ifndef AUDIO_NODE_ROLE_MASTER
#define AUDIO_NODE_ROLE_MASTER 1
#endif
#ifndef AUDIO_SOURCE_MODE_A2DP
#define AUDIO_SOURCE_MODE_A2DP 1
#endif
#ifndef AUDIO_TRANSPORT_MODE_ESPNOW
#define AUDIO_TRANSPORT_MODE_ESPNOW 1
#endif
#ifndef AUDIO_WIFI_MODE_AP
#define AUDIO_WIFI_MODE_AP 1
#endif
#ifndef AUDIO_WIFI_MODE_APSTA
#define AUDIO_WIFI_MODE_APSTA 0
#endif

// Секреты Wi-Fi. Задаются через config.env → generated_config.h, или через
// -DWA_* build-флаги, или через secrets_local.h. Дефолтные значения удалены
// по Этапу 2 миграции — секреты не должны храниться в коде.
// Если WA_DEV_ALLOW_DEFAULTS не определён, компиляция упадёт с #error, если
// какой-то секрет не задан. См. config/README.md.
#if !defined(WA_DEV_ALLOW_DEFAULTS)
#ifndef AUDIO_WIFI_SSID
#error "AUDIO_WIFI_SSID must be defined (set via -DWA_WIFI_SSID or define WA_DEV_ALLOW_DEFAULTS)"
#endif
static_assert(sizeof(AUDIO_WIFI_SSID) > 1, "AUDIO_WIFI_SSID must not be empty");
#ifndef AUDIO_WIFI_PASSWORD
#error "AUDIO_WIFI_PASSWORD must be defined (set via -DWA_WIFI_PASSWORD or define WA_DEV_ALLOW_DEFAULTS)"
#endif
static_assert(sizeof(AUDIO_WIFI_PASSWORD) > 1, "AUDIO_WIFI_PASSWORD must not be empty");
#ifndef AUDIO_WIFI_AP_SSID
#error "AUDIO_WIFI_AP_SSID must be defined (set via -DWA_WIFI_AP_SSID or define WA_DEV_ALLOW_DEFAULTS)"
#endif
static_assert(sizeof(AUDIO_WIFI_AP_SSID) > 1, "AUDIO_WIFI_AP_SSID must not be empty");
#ifndef AUDIO_WIFI_AP_PASSWORD
#error "AUDIO_WIFI_AP_PASSWORD must be defined (set via -DWA_WIFI_AP_PASSWORD or define WA_DEV_ALLOW_DEFAULTS)"
#endif
static_assert(sizeof(AUDIO_WIFI_AP_PASSWORD) > 1, "AUDIO_WIFI_AP_PASSWORD must not be empty");
#endif // !WA_DEV_ALLOW_DEFAULTS

#if defined(WA_DEV_ALLOW_DEFAULTS)
#ifndef AUDIO_WIFI_SSID
#define AUDIO_WIFI_SSID ""
#endif
#ifndef AUDIO_WIFI_PASSWORD
#define AUDIO_WIFI_PASSWORD ""
#endif
#ifndef AUDIO_WIFI_AP_SSID
#define AUDIO_WIFI_AP_SSID ""
#endif
#ifndef AUDIO_WIFI_AP_PASSWORD
#define AUDIO_WIFI_AP_PASSWORD ""
#endif
#endif // WA_DEV_ALLOW_DEFAULTS
#ifndef AUDIO_HOSTNAME
#define AUDIO_HOSTNAME "audio-master"
#endif
#ifndef AUDIO_UDP_PORT
#define AUDIO_UDP_PORT 5004
#endif
#ifndef AUDIO_ESPNOW_CHANNEL
#define AUDIO_ESPNOW_CHANNEL 6
#endif
// Ключи шифрования ESP-NOW (REPO_AUDIT V1): PMK (мастер-ключ) и LMK
// (локальный ключ пиров) — строго 16 байт. Должны совпадать у мастера и
// всех сателлитов. Задаются через config.env, -DWA_* флаги или secrets_local.h.
// Дефолтные значения удалены по Этапу 2 миграции.
#if !defined(WA_DEV_ALLOW_DEFAULTS)
#ifndef AUDIO_ESPNOW_PMK
#error "AUDIO_ESPNOW_PMK must be defined (set via -DWA_ESPNOW_PMK or define WA_DEV_ALLOW_DEFAULTS)"
#endif
static_assert(sizeof(AUDIO_ESPNOW_PMK) - 1 == 16, "AUDIO_ESPNOW_PMK: ровно 16 байт");
#ifndef AUDIO_ESPNOW_LMK
#error "AUDIO_ESPNOW_LMK must be defined (set via -DWA_ESPNOW_LMK or define WA_DEV_ALLOW_DEFAULTS)"
#endif
static_assert(sizeof(AUDIO_ESPNOW_LMK) - 1 == 16, "AUDIO_ESPNOW_LMK: ровно 16 байт");
#endif // !WA_DEV_ALLOW_DEFAULTS

#if defined(WA_DEV_ALLOW_DEFAULTS)
#ifndef AUDIO_ESPNOW_PMK
#define AUDIO_ESPNOW_PMK ""
#endif
#ifndef AUDIO_ESPNOW_LMK
#define AUDIO_ESPNOW_LMK ""
#endif
#endif // WA_DEV_ALLOW_DEFAULTS

// Ключ аутентификации UDP-аудио (C5.7 / REPO_AUDIT V4). HMAC-SHA256 ключ для
// проверки подлинности источника UDP-пакетов (порт 5004). Пустая строка =
// аутентификация отключена, принимаются только неаутентифицированные пакеты
// (магия 0xA210).
#ifndef AUDIO_UDP_AUTH_KEY
#define AUDIO_UDP_AUTH_KEY ""
#endif

// Проверка интернета (ТЗ_Веб §7)
#ifndef AUDIO_NET_CHECK_ENABLED
#define AUDIO_NET_CHECK_ENABLED 1
#endif
#ifndef AUDIO_NET_CHECK_URL
#define AUDIO_NET_CHECK_URL "http://connectivitycheck.gstatic.com/generate_204"
#endif
#ifndef AUDIO_NTP_SERVER
#define AUDIO_NTP_SERVER "pool.ntp.org"
#endif
#ifndef AUDIO_TIMEZONE
#define AUDIO_TIMEZONE "UTC0"
#endif

#ifndef AUDIO_SAMPLE_RATE
#define AUDIO_SAMPLE_RATE 48000
#endif

// В7: единая версия прошивки (раньше хардкодилась в web_server.h и docs).
// При релизе меняется здесь (+ CHANGELOG); build_flags могут переопределить.
#ifndef AUDIO_FW_VERSION
#define AUDIO_FW_VERSION "0.2.1"
#endif
#ifndef AUDIO_BITS_PER_SAMPLE
#define AUDIO_BITS_PER_SAMPLE 16
#endif
#ifndef AUDIO_CHANNELS
#define AUDIO_CHANNELS 2
#endif

#ifndef AUDIO_CROSSOVER_HZ
#define AUDIO_CROSSOVER_HZ 90
#endif
#ifndef AUDIO_DELAY_LEFT_MS
#define AUDIO_DELAY_LEFT_MS 0
#endif
#ifndef AUDIO_DELAY_RIGHT_MS
#define AUDIO_DELAY_RIGHT_MS 0
#endif
#ifndef AUDIO_DELAY_SUB_MS
#define AUDIO_DELAY_SUB_MS 0
#endif

// ESP32-S3: GPIO22-25 невалидны (внутренний SPI-флеш) — дефолты 5/4/6.
#ifndef AUDIO_I2S_BCK
#define AUDIO_I2S_BCK 5
#endif
#ifndef AUDIO_I2S_WS
#define AUDIO_I2S_WS 4
#endif
#ifndef AUDIO_I2S_DATA_OUT
#define AUDIO_I2S_DATA_OUT 6
#endif

// Канал Wi-Fi/ESP-NOW из конфига (config.env → AUDIO_ESPNOW_CHANNEL).
// На этом же канале должны работать сателлиты. В APSTA канал AP следует за
// STA-каналом домашней сети, поэтому в config.env задаётся канал роутера.
// (Перенесено из master_s3_config.h при реорганизации.)
constexpr uint8_t kDefaultWifiChannel = AUDIO_ESPNOW_CHANNEL;

#ifndef AUDIO_LEFT_SAT_MAC
#define AUDIO_LEFT_SAT_MAC {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0x01}
#endif
#ifndef AUDIO_RIGHT_SAT_MAC
#define AUDIO_RIGHT_SAT_MAC {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0x02}
#endif

namespace audio21 {

// Источник аудио и транспорт
enum class AudioSource : uint8_t { A2DP = 0, WiFi = 1 };
enum class TransportMode : uint8_t { EspNow = 0, Udp = 1 };

// Роль узла
enum class NodeRole : uint8_t { Master = 0, Satellite = 1 };
enum class SatelliteSide : uint8_t { Left = 0, Right = 1 };

// Режим Wi-Fi мастера
enum class WifiMode : uint8_t { ApDirect = 1, Sta = 0, ApSta = 2 };

// MAC-адрес (6 байт)
struct MacAddr {
    uint8_t bytes[6];

    bool operator==(const MacAddr& o) const { return memcmp(bytes, o.bytes, 6) == 0; }
    bool operator!=(const MacAddr& o) const { return !(*this == o); }

    static bool parse(const char* str, MacAddr& out) {
        int vals[6];
        if (sscanf(str, "%2x:%2x:%2x:%2x:%2x:%2x",
                   &vals[0], &vals[1], &vals[2], &vals[3], &vals[4], &vals[5]) != 6) {
            return false;
        }
        for (int i = 0; i < 6; i++) out.bytes[i] = static_cast<uint8_t>(vals[i]);
        return true;
    }
};

// Диапазоны задержек (мс) — по спецификации §6.9
constexpr int kMaxDelayMs = 200;
constexpr int kMinDelayMs = 0;

// Диапазоны кроссовера (Гц) — по спецификации §6.10
constexpr int kCrossoverMinHz = 70;
constexpr int kCrossoverMaxHz = 120;
constexpr int kCrossoverDefaultHz = 90;

// Диапазоны громкости (0..100)
constexpr int kVolumeMin = 0;
constexpr int kVolumeMax = 100;

// Версия схемы NVS (инкрементировать при изменении структуры NodeConfig).
static constexpr uint32_t kConfigVersion = 1;

// Текущая настройка узла (что хранится в NVS и отдаётся через API)
struct NodeConfig {
    uint32_t version = kConfigVersion;

    // --- Общие ---
    NodeRole role = NodeRole::Master;
    SatelliteSide side = SatelliteSide::Left;

    // --- Источник и транспорт ---
    AudioSource source = AudioSource::A2DP;
    TransportMode transport = TransportMode::EspNow;
    WifiMode wifiMode = WifiMode::Sta;

    // --- PCM ---
    uint32_t sampleRate = AUDIO_SAMPLE_RATE;
    uint8_t bitsPerSample = AUDIO_BITS_PER_SAMPLE;
    uint8_t channels = AUDIO_CHANNELS;

    // --- DSP ---
    int masterVolume = 50;        // 0..100 (общая громкость)
    bool mute = false;
    // Покомпонентные громкости (C2.2, ТЗ §7.5): 0..100, множители к master.
    int leftVolume = 50;
    int rightVolume = 50;
    int subVolume = 50;
    int crossoverHz = kCrossoverDefaultHz;
    int delayLeftMs = AUDIO_DELAY_LEFT_MS;
    int delayRightMs = AUDIO_DELAY_RIGHT_MS;
    int delaySubMs = AUDIO_DELAY_SUB_MS;

    // --- Сеть ---
    char wifiSsid[33] = AUDIO_WIFI_SSID;       // STA: домашняя сеть
    char wifiPassword[65] = AUDIO_WIFI_PASSWORD;
    char wifiApSsid[33] = AUDIO_WIFI_AP_SSID;       // AP мастера
    char wifiApPassword[65] = AUDIO_WIFI_AP_PASSWORD;
    char hostname[33] = AUDIO_HOSTNAME;
    uint16_t udpAudioPort = AUDIO_UDP_PORT;
    char udpAuthKey[64] = AUDIO_UDP_AUTH_KEY;

    // --- Статический IP для STA (C5.1) ---
    bool wifiStaDhcp = true;                    // true = DHCP, false = статический IP
    char wifiStaIp[16] = "192.168.1.100";       // статический IP
    char wifiStaGateway[16] = "192.168.1.1";    // шлюз
    char wifiStaNetmask[16] = "255.255.255.0";  // маска подсети
    char wifiStaDns[16] = "192.168.1.1";        // DNS сервер

    // --- Проверка интернета (ТЗ_Веб §7) ---
    bool netCheckEnabled = AUDIO_NET_CHECK_ENABLED;
    uint16_t netCheckIntervalSec = 30;              // интервал проверки, с
    uint16_t netCheckTimeoutMs = 5000;              // таймаут проверки, мс
    char netCheckUrl[96] = AUDIO_NET_CHECK_URL;     // endpoint проверки

    // --- NTP (ТЗ_Веб §7.5) ---
    bool ntpEnabled = true;
    char ntpServer[64] = AUDIO_NTP_SERVER;
    char timezone[24] = AUDIO_TIMEZONE;

    // --- Безопасность (ТЗ_Веб §18) ---
    // SHA-256(password + salt) администратора, hex-строка (64 символа).
    // Пустая строка = пароль не задан (первый запуск → /admin/setup).
    char adminPasswordHash[65] = "";
    bool authEnabled = false;   // пароль задан → требуется вход
    // S-1: при первом запуске требовать смену дефолтного пароля AP.
    // true = Web UI заблокирован до смены пароля через /api/wifi/ap_password.
    bool forcedPasswordChange = true;
    // V5: открытый ключ Ed25519 для проверки подписи OTA-образа (hex, 64 символа).
    // Пустая строка = подпись не требуется (обратная совместимость).
    // Настраивается в config.env как AUDIO_OTA_PUBLIC_KEY.
    char otaPublicKey[65] = "";

    // --- Сателлиты ---
    MacAddr leftSatMac = MacAddr{AUDIO_LEFT_SAT_MAC};
    MacAddr rightSatMac = MacAddr{AUDIO_RIGHT_SAT_MAC};

    // --- ESP-NOW ключи (аудит C-3) ---
    // Пустые строки = использовать compile-time макросы AUDIO_ESPNOW_PMK/LMK
    // (обратная совместимость со старыми NVS и прошивкой через config.env).
    // Мастер при первом запуске генерирует уникальные hex-ключи (32 символа)
    // и сохраняет в NVS; сателлиты получают те же значения при pairing.
    char espnowPmk[33] = "";
    char espnowLmk[33] = "";

    // --- GPIO ---
    uint8_t i2sBck = AUDIO_I2S_BCK;
    uint8_t i2sWs = AUDIO_I2S_WS;
    uint8_t i2sDataOut = AUDIO_I2S_DATA_OUT;

    // Ограничитель диапазонов (idempotent)
    void clamp() {
        if (masterVolume < kVolumeMin) masterVolume = kVolumeMin;
        if (masterVolume > kVolumeMax) masterVolume = kVolumeMax;
        if (leftVolume < kVolumeMin) leftVolume = kVolumeMin;
        if (leftVolume > kVolumeMax) leftVolume = kVolumeMax;
        if (rightVolume < kVolumeMin) rightVolume = kVolumeMin;
        if (rightVolume > kVolumeMax) rightVolume = kVolumeMax;
        if (subVolume < kVolumeMin) subVolume = kVolumeMin;
        if (subVolume > kVolumeMax) subVolume = kVolumeMax;
        if (crossoverHz < kCrossoverMinHz) crossoverHz = kCrossoverMinHz;
        if (crossoverHz > kCrossoverMaxHz) crossoverHz = kCrossoverMaxHz;
        if (delayLeftMs < kMinDelayMs) delayLeftMs = kMinDelayMs;
        if (delayLeftMs > kMaxDelayMs) delayLeftMs = kMaxDelayMs;
        if (delayRightMs < kMinDelayMs) delayRightMs = kMinDelayMs;
        if (delayRightMs > kMaxDelayMs) delayRightMs = kMaxDelayMs;
        if (delaySubMs < kMinDelayMs) delaySubMs = kMinDelayMs;
        if (delaySubMs > kMaxDelayMs) delaySubMs = kMaxDelayMs;
    }
};

// Дефолтная конфигурация из макросов (генерируются из config.env).
// Роль/источник/транспорт берутся из AUDIO_NODE_ROLE_MASTER,
// AUDIO_SOURCE_MODE_A2DP, AUDIO_TRANSPORT_MODE_ESPNOW.
inline NodeConfig defaultConfig() {
    NodeConfig cfg;
#if AUDIO_NODE_ROLE_MASTER
    cfg.role = NodeRole::Master;
#else
    cfg.role = NodeRole::Satellite;
#endif
#if AUDIO_SOURCE_MODE_A2DP
    cfg.source = AudioSource::A2DP;
#else
    cfg.source = AudioSource::WiFi;
#endif
#if AUDIO_TRANSPORT_MODE_ESPNOW
    cfg.transport = TransportMode::EspNow;
#else
    cfg.transport = TransportMode::Udp;
#endif
#if AUDIO_WIFI_MODE_APSTA
    cfg.wifiMode = WifiMode::ApSta;
#elif AUDIO_WIFI_MODE_AP
    cfg.wifiMode = WifiMode::ApDirect;
#else
    cfg.wifiMode = WifiMode::Sta;
#endif
    cfg.clamp();
    return cfg;
}

// Вспомогательные строковые конвертации для консоли/API
inline const char* sourceToString(AudioSource s) { return s == AudioSource::A2DP ? "a2dp" : "wifi"; }
inline const char* transportToString(TransportMode t) { return t == TransportMode::EspNow ? "espnow" : "udp"; }
inline const char* sideToString(SatelliteSide s) { return s == SatelliteSide::Left ? "left" : "right"; }
inline const char* wifiModeToString(WifiMode m) {
    switch (m) {
        case WifiMode::ApDirect: return "ap_direct";
        case WifiMode::ApSta: return "apsta_repeater";
        default: return "sta";
    }
}

} // namespace audio21