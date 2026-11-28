// node_config.hpp — структуры конфигурации узла и дефолты.
// Header-only. Загружает значения из сгенерированного generated_config.h,
// если он есть, иначе использует дефолты.
// Чистый C++17, без Arduino/IDF.
#pragma once

#include <cstdio>
#include <cstring>
#include <stdint.h>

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

#if !defined(WA_DEV_ALLOW_DEFAULTS)
#ifndef AUDIO_UDP_AUTH_KEY
#error "AUDIO_UDP_AUTH_KEY must be defined (set via -DWA_UDP_AUTH_KEY or define WA_DEV_ALLOW_DEFAULTS)"
#endif
static_assert(sizeof(AUDIO_UDP_AUTH_KEY) - 1 > 0, "AUDIO_UDP_AUTH_KEY must not be empty");
#endif // !WA_DEV_ALLOW_DEFAULTS

#if defined(WA_DEV_ALLOW_DEFAULTS)
#ifndef AUDIO_UDP_AUTH_KEY
#define AUDIO_UDP_AUTH_KEY ""
#endif
#endif // WA_DEV_ALLOW_DEFAULTS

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

#ifndef AUDIO_I2S_BCK
#define AUDIO_I2S_BCK 5
#endif
#ifndef AUDIO_I2S_WS
#define AUDIO_I2S_WS 4
#endif
#ifndef AUDIO_I2S_DATA_OUT
#define AUDIO_I2S_DATA_OUT 6
#endif

constexpr uint8_t kDefaultWifiChannel = AUDIO_ESPNOW_CHANNEL;

#ifndef AUDIO_LEFT_SAT_MAC
#define AUDIO_LEFT_SAT_MAC {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0x01}
#endif
#ifndef AUDIO_RIGHT_SAT_MAC
#define AUDIO_RIGHT_SAT_MAC {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0x02}
#endif

namespace audio21 {

enum class AudioSource : uint8_t { A2DP = 0, WiFi = 1 };
enum class TransportMode : uint8_t { EspNow = 0, Udp = 1 };

enum class NodeRole : uint8_t { Master = 0, Satellite = 1 };
enum class SatelliteSide : uint8_t { Left = 0, Right = 1 };

enum class WifiMode : uint8_t { ApDirect = 1, Sta = 0, ApSta = 2 };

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

constexpr int kMaxDelayMs = 200;
constexpr int kMinDelayMs = 0;

constexpr int kCrossoverMinHz = 70;
constexpr int kCrossoverMaxHz = 120;
constexpr int kCrossoverDefaultHz = 90;

constexpr int kVolumeMin = 0;
constexpr int kVolumeMax = 100;

static constexpr uint32_t kConfigVersion = 1;

struct NodeConfig {
    uint32_t version = kConfigVersion;

    NodeRole role = NodeRole::Master;
    SatelliteSide side = SatelliteSide::Left;

    AudioSource source = AudioSource::A2DP;
    TransportMode transport = TransportMode::EspNow;
    WifiMode wifiMode = WifiMode::ApDirect;

    uint32_t sampleRate = AUDIO_SAMPLE_RATE;
    uint8_t bitsPerSample = AUDIO_BITS_PER_SAMPLE;
    uint8_t channels = AUDIO_CHANNELS;

    int masterVolume = 50;
    bool mute = false;
    int leftVolume = 50;
    int rightVolume = 50;
    int subVolume = 50;
    int crossoverHz = kCrossoverDefaultHz;
    int delayLeftMs = AUDIO_DELAY_LEFT_MS;
    int delayRightMs = AUDIO_DELAY_RIGHT_MS;
    int delaySubMs = AUDIO_DELAY_SUB_MS;

    char wifiSsid[33] = AUDIO_WIFI_SSID;
    char wifiPassword[65] = AUDIO_WIFI_PASSWORD;
    char wifiApSsid[33] = AUDIO_WIFI_AP_SSID;
    char wifiApPassword[65] = AUDIO_WIFI_AP_PASSWORD;
    char hostname[33] = AUDIO_HOSTNAME;
    uint16_t udpAudioPort = AUDIO_UDP_PORT;
    char udpAuthKey[64] = AUDIO_UDP_AUTH_KEY;

    bool wifiStaDhcp = true;
    char wifiStaIp[16] = "192.168.1.100";
    char wifiStaGateway[16] = "192.168.1.1";
    char wifiStaNetmask[16] = "255.255.255.0";
    char wifiStaDns[16] = "192.168.1.1";

    bool netCheckEnabled = AUDIO_NET_CHECK_ENABLED;
    uint16_t netCheckIntervalSec = 30;
    uint16_t netCheckTimeoutMs = 5000;
    char netCheckUrl[96] = AUDIO_NET_CHECK_URL;

    bool ntpEnabled = true;
    char ntpServer[64] = AUDIO_NTP_SERVER;
    char timezone[24] = AUDIO_TIMEZONE;

    char adminPasswordHash[65] = "";
    bool authEnabled = false;
    bool forcedPasswordChange = true;
    char otaPublicKey[65] = "";

    MacAddr leftSatMac = MacAddr{AUDIO_LEFT_SAT_MAC};
    MacAddr rightSatMac = MacAddr{AUDIO_RIGHT_SAT_MAC};

    char espnowPmk[33] = "";
    char espnowLmk[33] = "";

    uint8_t i2sBck = AUDIO_I2S_BCK;
    uint8_t i2sWs = AUDIO_I2S_WS;
    uint8_t i2sDataOut = AUDIO_I2S_DATA_OUT;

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
