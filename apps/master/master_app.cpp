// master_app.cpp — бизнес-логика мастера (сабвуфер).
// Принадлежит apps/master/ (ADR 0002). core/ DSP + platform/arduino/ HAL.
// Адаптировано из firmware/master_s3/src/master_app.cpp.
#include "master_app.h"

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <esp_task_wdt.h>
#include <memory>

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
#include "platform/arduino/arduino_console.hpp"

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
static IConsole* g_console = nullptr;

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

// ============================================================================
// WebServerCallbacks — реализация через core/ DSP + platform/arduino/ HAL
// ============================================================================

// --- Audio callbacks ---

static int getStatusCallback(char* buf, size_t bufSize) {
    return snprintf(buf, bufSize,
        "{\"volume\":%d,\"crossover\":%d,\"mute\":%s,\"left\":\"%s\",\"right\":\"%s\"}",
        g_cfg.masterVolume, g_cfg.crossoverHz,
        g_cfg.mute ? "true" : "false",
        g_leftOnline ? "online" : "offline",
        g_rightOnline ? "online" : "offline");
}

static WaErr setVolumeCallback(int volume) {
    g_cfg.masterVolume = volume;
    g_pipeline.setVolume(volume);
    return WaErr::Ok;
}

static int getVolumeCallback(void) { return g_cfg.masterVolume; }

static WaErr setMuteCallback(bool mute) {
    g_cfg.mute = mute;
    g_pipeline.setMute(mute);
    return WaErr::Ok;
}

static bool getMuteCallback(void) { return g_cfg.mute; }

static WaErr setToneCallback(float bass, float treble) {
    g_pipeline.setTone(bass, treble);
    return WaErr::Ok;
}

static void getToneCallback(float* bass, float* treble) {
    *bass = 0.0f; *treble = 0.0f;
}

static WaErr setChannelVolumesCallback(int left, int right, int sub) {
    g_pipeline.setChannelVolumes(left, right, sub);
    return WaErr::Ok;
}

static void getChannelVolumesCallback(int* left, int* right, int* sub) {
    *left = g_cfg.leftVolume; *right = g_cfg.rightVolume; *sub = g_cfg.subVolume;
}

static WaErr setCrossoverHzCallback(int hz) {
    g_cfg.crossoverHz = hz;
    g_pipeline.setCrossoverHz(hz);
    return WaErr::Ok;
}

static int getCrossoverHzCallback(void) { return g_cfg.crossoverHz; }

static WaErr setDelayCallback(const char* channel, int delayMs) {
    if (strcmp(channel, "left") == 0 && g_delayLeft)
        g_delayLeft->setDelayMs(static_cast<uint32_t>(delayMs));
    else if (strcmp(channel, "right") == 0 && g_delayRight)
        g_delayRight->setDelayMs(static_cast<uint32_t>(delayMs));
    else if (strcmp(channel, "sub") == 0 && g_delaySub)
        g_delaySub->setDelayMs(static_cast<uint32_t>(delayMs));
    return WaErr::Ok;
}

static int getDelayCallback(const char* channel) {
    if (strcmp(channel, "left") == 0 && g_delayLeft)
        return g_delayLeft->delayMs();
    if (strcmp(channel, "right") == 0 && g_delayRight)
        return g_delayRight->delayMs();
    if (strcmp(channel, "sub") == 0 && g_delaySub)
        return g_delaySub->delayMs();
    return 0;
}

// --- Wifi callbacks ---

static int wifiScanCallback(char* buf, size_t bufSize) {
    return snprintf(buf, bufSize, "{\"ok\":true}");
}

static WaErr wifiSetModeCallback(int mode) {
    (void)mode;
    return WaErr::Ok;
}

static WaErr wifiSetApPasswordCallback(const char* pwd) {
    (void)pwd;
    return WaErr::Ok;
}

static WaErr setHostnameCallback(const char* hostname) {
    strncpy(g_cfg.hostname, hostname, sizeof(g_cfg.hostname) - 1);
    g_cfg.hostname[sizeof(g_cfg.hostname) - 1] = '\0';
    return WaErr::Ok;
}

static int getWifiConfigCallback(char* buf, size_t bufSize) {
    return snprintf(buf, bufSize, "{\"mode\":%d,\"ssid\":\"%s\"}",
                    (int)g_cfg.wifiMode, g_cfg.wifiSsid);
}

static WaErr setWifiConfigCallback(const char* json) {
    (void)json;
    return WaErr::Ok;
}

// --- Network callbacks ---

static int netInternetStatusCallback(char* buf, size_t bufSize) {
    return snprintf(buf, bufSize, "{\"connected\":false,\"hasIp\":false,\"interface\":\"none\"}");
}

static WaErr netInternetCheckCallback(void) {
    return WaErr::Ok;
}

// --- Config callbacks ---

static int configExportCallback(char* buf, size_t bufSize) {
    return snprintf(buf, bufSize, "{\"version\":%u}", g_cfg.version);
}

static WaErr configImportCallback(const char* json) {
    (void)json;
    return WaErr::Ok;
}

static int logsGetCallback(char* buf, size_t bufSize) {
    return snprintf(buf, bufSize, "{\"logs\":[]}");
}

static int diagnosticsGetCallback(char* buf, size_t bufSize) {
    return snprintf(buf, bufSize, "{\"ok\":true,\"heap\":%u}",
                    (unsigned)ESP.getFreeHeap());
}

// --- Agent callbacks ---

static int agentHealthCallback(char* buf, size_t bufSize) {
    return snprintf(buf, bufSize, "{\"ok\":true,\"heap\":%u}",
                    (unsigned)ESP.getFreeHeap());
}

static int agentDiagnosticsCallback(char* buf, size_t bufSize) {
    return snprintf(buf, bufSize, "{\"ok\":true,\"heap\":%u,\"tx_packets\":%u}",
                    (unsigned)ESP.getFreeHeap(), (unsigned)g_txPackets);
}

static int agentPingCallback(char* buf, size_t bufSize) {
    return snprintf(buf, bufSize, "{\"pong\":true}");
}

// --- System callbacks ---

static WaErr rebootCallback(void) {
    esp_restart();
    return WaErr::Ok;
}

static WaErr factoryResetCallback(void) {
    return WaErr::Ok;
}

static WaErr otaUpdateCallback(const char* url) {
    (void)url;
    return WaErr::Ok;
}

static WaErr otaUpdateFileCallback(const uint8_t* data, size_t size,
                                    const char* signatureHex) {
    (void)data; (void)size; (void)signatureHex;
    return WaErr::Ok;
}

// --- Auth callbacks ---

static const char* getCsrfTokenCallback(void) { return ""; }

static bool validateCsrfTokenCallback(const char* token) {
    (void)token;
    return true;
}

static int loginCallback(const char* username, const char* password,
                         char* tokenOut, size_t tokenOutSize) {
    (void)username; (void)password; (void)tokenOut; (void)tokenOutSize;
    return -1;
}

static WaErr logoutCallback(const char* token) {
    (void)token;
    return WaErr::Ok;
}

static WaErr adminSetupCallback(const char* username, const char* password) {
    (void)username; (void)password;
    return WaErr::Ok;
}

// --- Console command handlers ---

static ConsoleResult cmdHelp(const std::vector<std::string>& args) {
    (void)args;
    return ConsoleResult{true,
        "Commands:\n"
        "  status           — показать статус\n"
        "  volume <0-100>   — установить громкость\n"
        "  mute <on|off>    — вкл/выкл mute\n"
        "  crossover <Hz>   — установить кроссовер\n"
        "  delay <ms>       — задержка сабвуфера\n"
        "  tone <bass> <treble> — эквалайзер\n"
        "  help             — эта справка"};
}

static ConsoleResult cmdStatus(const std::vector<std::string>& args) {
    (void)args;
    char buf[128];
    int n = snprintf(buf, sizeof(buf),
        "vol=%d%% mute=%s xover=%dHz left=%s right=%s",
        g_cfg.masterVolume,
        g_cfg.mute ? "on" : "off",
        g_cfg.crossoverHz,
        g_leftOnline ? "online" : "offline",
        g_rightOnline ? "online" : "offline");
    return ConsoleResult{true, std::string(buf, (size_t)n)};
}

static ConsoleResult cmdVolume(const std::vector<std::string>& args) {
    if (args.empty()) return ConsoleResult{false, "usage: volume <0-100>"};
    int v = 0;
    try { v = std::stoi(args[0]); } catch (...) { return ConsoleResult{false, "invalid volume"}; }
    if (v < 0 || v > 100) return ConsoleResult{false, "volume must be 0-100"};
    g_cfg.masterVolume = v;
    g_pipeline.setVolume(v);
    char buf[64];
    int n = snprintf(buf, sizeof(buf), "volume=%d%%", v);
    return ConsoleResult{true, std::string(buf, (size_t)n)};
}

static ConsoleResult cmdMute(const std::vector<std::string>& args) {
    if (args.empty()) return ConsoleResult{false, "usage: mute <on|off>"};
    bool m = (args[0] == "on" || args[0] == "1");
    g_cfg.mute = m;
    g_pipeline.setMute(m);
    return ConsoleResult{true, m ? "mute=on" : "mute=off"};
}

static ConsoleResult cmdCrossover(const std::vector<std::string>& args) {
    if (args.empty()) return ConsoleResult{false, "usage: crossover <Hz>"};
    int hz = 0;
    try { hz = std::stoi(args[0]); } catch (...) { return ConsoleResult{false, "invalid crossover"}; }
    g_cfg.crossoverHz = hz;
    g_pipeline.setCrossoverHz(hz);
    char buf[64];
    int n = snprintf(buf, sizeof(buf), "crossover=%d Hz", hz);
    return ConsoleResult{true, std::string(buf, (size_t)n)};
}

static ConsoleResult cmdDelay(const std::vector<std::string>& args) {
    if (args.empty()) return ConsoleResult{false, "usage: delay <ms>"};
    int ms = 0;
    try { ms = std::stoi(args[0]); } catch (...) { return ConsoleResult{false, "invalid delay"}; }
    if (g_delaySub) g_delaySub->setDelayMs(static_cast<uint32_t>(ms));
    char buf[64];
    int n = snprintf(buf, sizeof(buf), "delay=%d ms", ms);
    return ConsoleResult{true, std::string(buf, (size_t)n)};
}

static ConsoleResult cmdTone(const std::vector<std::string>& args) {
    if (args.size() < 2) return ConsoleResult{false, "usage: tone <bass> <treble>"};
    float bass = 0.0f, treble = 0.0f;
    try { bass = std::stof(args[0]); } catch (...) { return ConsoleResult{false, "invalid bass"}; }
    try { treble = std::stof(args[1]); } catch (...) { return ConsoleResult{false, "invalid treble"}; }
    g_pipeline.setTone(bass, treble);
    return ConsoleResult{true, "tone set"};
}

// --- Сборка полной структуры колбэков ---

static WebServerCallbacks buildWebCallbacks() {
    WebServerCallbacks cb{};

    // Audio
    cb.audio.getStatus = getStatusCallback;
    cb.audio.setVolume = setVolumeCallback;
    cb.audio.getVolume = getVolumeCallback;
    cb.audio.setMute = setMuteCallback;
    cb.audio.getMute = getMuteCallback;
    cb.audio.setTone = setToneCallback;
    cb.audio.getTone = getToneCallback;
    cb.audio.setChannelVolumes = setChannelVolumesCallback;
    cb.audio.getChannelVolumes = getChannelVolumesCallback;
    cb.audio.setCrossoverHz = setCrossoverHzCallback;
    cb.audio.getCrossoverHz = getCrossoverHzCallback;
    cb.audio.setDelay = setDelayCallback;
    cb.audio.getDelay = getDelayCallback;

    // Wifi
    cb.wifi.wifiScan = wifiScanCallback;
    cb.wifi.wifiSetMode = wifiSetModeCallback;
    cb.wifi.wifiSetApPassword = wifiSetApPasswordCallback;
    cb.wifi.setHostname = setHostnameCallback;
    cb.wifi.getWifiConfig = getWifiConfigCallback;
    cb.wifi.setWifiConfig = setWifiConfigCallback;

    // Network
    cb.network.netInternetStatus = netInternetStatusCallback;
    cb.network.netInternetCheck = netInternetCheckCallback;

    // Config
    cb.config.configExport = configExportCallback;
    cb.config.configImport = configImportCallback;
    cb.config.logsGet = logsGetCallback;
    cb.config.diagnosticsGet = diagnosticsGetCallback;

    // Agent
    cb.agent.agentHealth = agentHealthCallback;
    cb.agent.agentDiagnostics = agentDiagnosticsCallback;
    cb.agent.agentPing = agentPingCallback;

    // System
    cb.system.reboot = rebootCallback;
    cb.system.factoryReset = factoryResetCallback;
    cb.system.otaUpdate = otaUpdateCallback;
    cb.system.otaUpdateFile = otaUpdateFileCallback;

    // Auth
    cb.auth.getCsrfToken = getCsrfTokenCallback;
    cb.auth.validateCsrfToken = validateCsrfTokenCallback;
    cb.auth.login = loginCallback;
    cb.auth.logout = logoutCallback;
    cb.auth.adminSetup = adminSetupCallback;

    return cb;
}

// ============================================================================
// Вспомогательные функции
// ============================================================================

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

// ============================================================================
// Точки входа
// ============================================================================

void master_app_init(void) {
    // Platform-объекты
    g_time   = create_time();
    g_nvs    = create_nvs();
    g_espnow = create_espnow();
    g_udp    = create_udp();
    g_i2s    = create_i2s();
    g_web    = create_web();

    // Загрузка конфига из NVS (заглушка — будет расширено на Этапе 7)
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

    // Web сервер — регистрация колбэков
    g_web->begin(80);
    g_web->setCallbacks(buildWebCallbacks());

    // Serial-консоль
    g_console = create_console();
    g_console->begin(115200);
    g_console->on("help", cmdHelp);
    g_console->on("status", cmdStatus);
    g_console->on("volume", cmdVolume);
    g_console->on("mute", cmdMute);
    g_console->on("crossover", cmdCrossover);
    g_console->on("delay", cmdDelay);
    g_console->on("tone", cmdTone);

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
    g_console->poll();
}
