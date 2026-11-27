// master_app.cpp — Arduino-адаптер мастера (Этап 5).
// core/ DSP + platform/arduino/ HAL. Адаптировано из firmware/master_s3/src/main.cpp.
#include "master_app.h"

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <esp_task_wdt.h>
#include <memory>
#include <atomic>

// core/ DSP
#include "wa/dsp/pcm_pipeline.hpp"
#include "wa/dsp/delay_line.hpp"
#include "wa/dsp/jitter_buffer.hpp"
#include "wa/dsp/volume_control.hpp"
#include "wa/dsp/crossover.hpp"
#include "wa/dsp/drift_correction.hpp"

// core/ transport
#include "wa/transport/audio_packet.hpp"
#include "wa/transport/udp_audio_packet.hpp"
#include "wa/transport/auth.hpp"

// core/ config
#include "wa/config/node_config.hpp"

// platform/arduino/ factory
#include "platform/arduino/arduino_time.hpp"
#include "platform/arduino/arduino_nvs.hpp"
#include "platform/arduino/arduino_espnow.hpp"
#include "platform/arduino/arduino_udp.hpp"
#include "platform/arduino/arduino_i2s.hpp"
#include "platform/arduino/arduino_web.hpp"

// Существующие модули прошивки (Web UI, OLED, энкодер, консоль)
#include "node_config.h"
#include "storage.h"
#include "logger.h"
#include "web_server.h"
#include "logs.h"
#include "wifi_store.h"
#include "internet_check.h"
#include "udp_transport.h"
#include "udp_audio_receiver.h"
#include "common/console.h"
#include "common/ui/display.h"
#include "common/ui/encoder.h"

using namespace audio21;
using namespace audio21::platform::arduino;

static const char *TAG = "master";

static constexpr uint32_t kSampleRate = 48000;
static constexpr uint32_t kJitterTargetMs = 30;
static constexpr uint32_t kDelaySubMs = 40;
static constexpr uint16_t kUdpAudioPort = 5004;
static constexpr size_t kBatchSamples = 117;
static constexpr uint32_t kMaxDelayMs = 200;
static constexpr uint32_t kSatelliteTimeoutMs = 6000;
static constexpr uint32_t kDiscoveryIntervalMs = 3000;

// Глобальные platform-объекты (создаются в init)
static ITime*   g_time   = nullptr;
static INvs*    g_nvs    = nullptr;
static IEspNow* g_espnow = nullptr;
static IUdp*    g_udp    = nullptr;
static II2s*    g_i2s    = nullptr;
static IWeb*    g_web    = nullptr;

// DSP-объекты core/
static PcmPipeline g_pipeline;
static JitterBuffer g_jitter{kMasterJitterCapacity};
static DelayLine* g_delayLeft = nullptr;
static DelayLine* g_delayRight = nullptr;
static DelayLine* g_delaySub = nullptr;
static DriftCorrector g_drift;

// TX батчи на сателлиты
static int16_t g_txLeft[kBatchSamples];
static int16_t g_txRight[kBatchSamples];
static size_t g_txCount = 0;
static uint32_t g_txPacketId = 0;
static uint32_t g_txPackets = 0;

// Состояние
static NodeConfig g_cfg;
static bool g_i2sOn = false;
static bool g_leftOnline = false;
static bool g_rightOnline = false;
static uint32_t g_lastLeftSeenMs = 0;
static uint32_t g_lastRightSeenMs = 0;
static uint32_t g_heartbeatsRx = 0;
static uint32_t g_heartbeatsTx = 0;
static uint32_t g_lastDiscoveryMs = 0;
static uint32_t g_audioOutLastMs = 0;
static uint32_t g_toneUntilMs = 0;
static uint32_t g_toneFreq = 440;
static uint32_t g_tonePhase = 0;
static constexpr float kToneAmp = 0.2f;

// Web UI callbacks (заглушки — будет расширено на Этапе 6)
static int getStatusCallback(char* buf, size_t bufSize) {
    return snprintf(buf, bufSize,
        "{\"volume\":%d,\"crossover\":%d,\"mute\":%s,\"left\":\"%s\",\"right\":\"%s\"}",
        g_cfg.masterVolume, g_cfg.crossoverHz,
        g_cfg.mute ? "true" : "false",
        g_leftOnline ? "online" : "offline",
        g_rightOnline ? "online" : "offline");
}

static esp_err_t setVolumeCallback(int volume) {
    g_cfg.masterVolume = volume;
    g_pipeline.setVolume(volume);
    return ESP_OK;
}

static int getVolumeCallback(void) { return g_cfg.masterVolume; }

static esp_err_t setMuteCallback(bool mute) {
    g_cfg.mute = mute;
    g_pipeline.setMute(mute);
    return ESP_OK;
}

static bool getMuteCallback(void) { return g_cfg.mute; }

static const WebServerCallbacks g_webCallbacks = {
    .getStatus = getStatusCallback,
    .setVolume = setVolumeCallback,
    .getVolume = getVolumeCallback,
    .setMute = setMuteCallback,
    .getMute = getMuteCallback,
    .setTone = [](float, float) -> esp_err_t { return ESP_OK; },
    .getTone = [](float*, float*) {},
    .setChannelVolumes = [](int, int, int) -> esp_err_t { return ESP_OK; },
    .getChannelVolumes = [](int*, int*, int*) {},
    .setCrossoverHz = [](int hz) -> esp_err_t {
        g_cfg.crossoverHz = hz;
        g_pipeline.setCrossoverHz(hz);
        return ESP_OK;
    },
    .getCrossoverHz = []() -> int { return g_cfg.crossoverHz; },
    .setDelay = [](const char*, int) -> esp_err_t { return ESP_OK; },
    .getDelay = [](const char*) -> int { return 0; },
    .wifiScan = [](char* buf, size_t bufSize) -> int {
        return snprintf(buf, bufSize, "{\"ok\":true}");
    },
    .wifiSetMode = [](int) -> esp_err_t { return ESP_OK; },
    .wifiSetApPassword = [](const char*) -> esp_err_t { return ESP_OK; },
    .setHostname = [](const char* hostname) -> esp_err_t {
        strncpy(g_cfg.hostname, hostname, sizeof(g_cfg.hostname) - 1);
        g_cfg.hostname[sizeof(g_cfg.hostname) - 1] = '\0';
        return ESP_OK;
    },
    .netInternetStatus = [](char*, size_t) -> int { return 0; },
    .netInternetCheck = []() -> esp_err_t { return ESP_OK; },
    .configExport = [](char* buf, size_t bufSize) -> int {
        return snprintf(buf, bufSize, "{\"version\":%u}", g_cfg.version);
    },
    .configImport = [](const char*) -> esp_err_t { return ESP_OK; },
    .logsGet = [](char* buf, size_t bufSize) -> int {
        return snprintf(buf, bufSize, "{\"logs\":[]}");
    },
    .diagnosticsGet = [](char* buf, size_t bufSize) -> int {
        return snprintf(buf, bufSize, "{\"ok\":true}");
    },
    .agentHealth = [](char* buf, size_t bufSize) -> int {
        return snprintf(buf, bufSize, "{\"ok\":true}");
    },
    .agentDiagnostics = [](char* buf, size_t bufSize) -> int {
        return snprintf(buf, bufSize, "{\"ok\":true}");
    },
    .agentPing = [](char* buf, size_t bufSize) -> int {
        return snprintf(buf, bufSize, "{\"pong\":true}");
    },
    .reboot = []() -> esp_err_t { esp_restart(); return ESP_OK; },
    .factoryReset = []() -> esp_err_t { return ESP_OK; },
    .otaUpdate = [](const char*) -> esp_err_t { return ESP_OK; },
    .otaUpdateFile = [](const uint8_t*, size_t, const char*) -> esp_err_t {
        return ESP_OK;
    },
    .getWifiConfig = [](char* buf, size_t bufSize) -> int {
        return snprintf(buf, bufSize, "{\"mode\":%d,\"ssid\":\"%s\"}",
                        (int)g_cfg.wifiMode, g_cfg.wifiSsid);
    },
    .setWifiConfig = [](const char*) -> esp_err_t { return ESP_OK; },
    .getCsrfToken = []() -> const char* { return ""; },
    .validateCsrfToken = [](const char*) -> bool { return true; },
    .login = [](const char*, const char*, char*, size_t) -> int { return -1; },
    .logout = [](const char*) -> esp_err_t { return ESP_OK; },
    .adminSetup = [](const char*, const char*) -> esp_err_t { return ESP_OK; },
};

// Генерация тестового тона
static void toneTick() {
    if (g_toneUntilMs == 0) return;
    uint32_t now = millis();
    if (now >= g_toneUntilMs) {
        g_toneUntilMs = 0;
        Logger::info("audio", "tone stopped");
        return;
    }
    if (!g_i2sOn) {
        g_toneUntilMs = 0;
        return;
    }
    int32_t elapsed = static_cast<int32_t>(now - g_audioOutLastMs);
    if (elapsed < 0) elapsed = 0;
    if (elapsed > 100) elapsed = 100;
    g_audioOutLastMs = now;
    uint32_t budget = static_cast<uint32_t>(elapsed) * kSampleRate / 1000u;
    const uint32_t phaseStep =
        (uint32_t)((g_toneFreq * 65536.0f) / (float)kSampleRate);
    constexpr size_t kChunk = 128;
    int16_t buf[kChunk];
    while (budget > 0) {
        size_t chunk = budget > kChunk ? kChunk : budget;
        for (size_t i = 0; i < chunk; i++) {
            g_tonePhase += phaseStep;
            float ph = (float)(g_tonePhase >> 16) * (2.0f * PI) / 65536.0f;
            buf[i] = (int16_t)(kToneAmp * 32767.0f * sinf(ph));
        }
        g_i2s->write(buf, chunk);
        budget -= chunk;
    }
}

static void audioOutTick(uint32_t samplesBudget) {
    if (!g_i2sOn) return;
    constexpr size_t kI2sChunk = 128;
    int16_t buf[kI2sChunk];
    while (samplesBudget > 0) {
        size_t chunk = samplesBudget > kI2sChunk ? kI2sChunk : samplesBudget;
        for (size_t i = 0; i < chunk; i++) {
            int16_t s = 0;
            g_jitter.pop(s);
            buf[i] = s;
        }
        g_i2s->write(buf, chunk);
        samplesBudget -= chunk;
    }
}

static void flushTxBatch() {
    size_t txCount = g_txCount;
    g_txCount = 0;
    if (txCount == 0) return;

    uint8_t buf[16 + 234];
    AudioPacketHeader hdr = {};
    hdr.magic = kPacketMagic;
    hdr.protocolVersion = kProtocolVersion;
    hdr.channel = kChannelLeft;
    hdr.sampleFormat = kSampleFormatInt16;
    hdr.payloadLength = (uint16_t)(txCount * sizeof(int16_t));
    hdr.timestampMs = millis();
    hdr.packetId = g_txPacketId++;
    size_t n = sizeof(hdr) + hdr.payloadLength;
    memcpy(buf, &hdr, sizeof(hdr));
    memcpy(buf + sizeof(hdr), g_txLeft, hdr.payloadLength);

    MacAddr leftMac;
    MacAddr::parse(g_cfg.leftSatMac.bytes, leftMac); // упрощённо
    (void)leftMac;
    g_espnow->send_broadcast(buf, n);

    hdr.channel = kChannelRight;
    hdr.packetId = g_txPacketId++;
    n = sizeof(hdr) + hdr.payloadLength;
    memcpy(buf, &hdr, sizeof(hdr));
    memcpy(buf + sizeof(hdr), g_txRight, hdr.payloadLength);
    g_espnow->send_broadcast(buf, n);
    g_txPackets += 2;
}

static void discoveryTick(uint32_t nowMs) {
    if (nowMs - g_lastDiscoveryMs >= kDiscoveryIntervalMs) {
        g_lastDiscoveryMs = nowMs;
        uint8_t pkt[16];
        AudioPacketHeader hdr = {};
        hdr.magic = kPacketMagic;
        hdr.protocolVersion = kProtocolVersion;
        hdr.flags = kFlagDiscoveryRequest;
        hdr.channel = 0x00;
        hdr.sampleFormat = kSampleFormatInt16;
        hdr.payloadLength = 0;
        hdr.timestampMs = nowMs;
        hdr.packetId = 0;
        memcpy(pkt, &hdr, sizeof(hdr));
        g_espnow->send_broadcast(pkt, sizeof(AudioPacketHeader));
        g_heartbeatsTx++;
    }
}

void master_app_init(void) {
    // Platform-объекты
    g_time   = create_time();
    g_nvs    = create_nvs();
    g_espnow = create_espnow();
    g_udp    = create_udp();
    g_i2s    = create_i2s();
    g_web    = create_web();

    // Загрузка конфига из NVS (заглушка — будет расширено на Этапе 6)
    g_cfg = NodeConfig();
    g_cfg.clamp();

    // DSP конвейер
    g_pipeline.configure((float)kSampleRate);
    g_pipeline.setCrossoverHz(g_cfg.crossoverHz);
    g_pipeline.setVolume(g_cfg.masterVolume);
    g_pipeline.setMute(g_cfg.mute);
    g_pipeline.setChannelVolumes(g_cfg.leftVolume, g_cfg.rightVolume, g_cfg.subVolume);
    g_pipeline.reset();

    // Jitter buffer
    g_jitter.setTargetMs(kJitterTargetMs, kSampleRate);

    // Линии задержки
    g_delayLeft = new DelayLine(kMaxDelayMs, kSampleRate);
    g_delayRight = new DelayLine(kMaxDelayMs, kSampleRate);
    g_delaySub = new DelayLine(kDelaySubMs, kSampleRate);
    g_delayLeft->setDelayMs(static_cast<uint32_t>(g_cfg.delayLeftMs));
    g_delayRight->setDelayMs(static_cast<uint32_t>(g_cfg.delayRightMs));
    g_delaySub->setDelayMs(static_cast<uint32_t>(g_cfg.delaySubMs));

    // ESP-NOW
    g_espnow->begin();
    MacAddr peerLeft{0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0x01};
    MacAddr peerRight{0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0x02};
    g_espnow->add_peer(peerLeft, true);
    g_espnow->add_peer(peerRight, true);

    // I2S
    I2sPins pins{(int)g_cfg.i2sBck, (int)g_cfg.i2sWs, (int)g_cfg.i2sDataOut};
    I2sConfig icfg{kSampleRate, 16, 1, true};
    g_i2s->init(pins, icfg);
    g_i2sOn = g_i2s->is_initialized();

    // Web сервер
    g_web->begin(80);
    for (int i = 0; ; i++) {
        // Регистрация callbacks будет через platform/web на Этапе 6
        break;
    }

    Logger::info(TAG, "master_app_init complete");
}

void master_app_loop(void) {
    esp_task_wdt_reset();

    uint32_t nowMs = millis();

    // Аудио-вывод: бюджет привязан к времени
    uint32_t elapsed = nowMs - g_audioOutLastMs;
    if (elapsed > 100) elapsed = 100;
    g_audioOutLastMs = nowMs;
    uint32_t samplesBudget = elapsed * kSampleRate / 1000u;
    audioOutTick(samplesBudget);

    // TX батч на сателлиты
    if (g_txCount >= kBatchSamples) {
        flushTxBatch();
    }

    // Discovery-запрос
    discoveryTick(nowMs);

    // Тестовый тон
    toneTick();

    // Периодический лог
    static uint32_t loopCounter = 0;
    if (++loopCounter % 500 == 0) {
        Logger::infof(TAG, "loop: heap=%u, tx_packets=%u",
                      (unsigned)ESP.getFreeHeap(), (unsigned)g_txPackets);
    }

    delay(10);
}
