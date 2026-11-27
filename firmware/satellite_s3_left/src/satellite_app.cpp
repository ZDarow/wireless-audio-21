// satellite_app.cpp — спутник левого канала (Этап 5).
// Приём аудио от мастера по ESP-NOW → JitterBuffer → DelayLine → VolumeControl → I2S.
#include "satellite_app.h"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_task_wdt.h>
#include <memory>

// core/ DSP
#include "wa/dsp/jitter_buffer.hpp"
#include "wa/dsp/delay_line.hpp"
#include "wa/dsp/volume_control.hpp"

// core/ transport
#include "wa/transport/audio_packet.hpp"

// core/ config
#include "wa/config/node_config.hpp"

// platform/arduino/ factory
#include "platform/arduino/arduino_time.hpp"
#include "platform/arduino/arduino_espnow.hpp"
#include "platform/arduino/arduino_i2s.hpp"

using namespace audio21;
using namespace audio21::platform::arduino;

static const char *TAG = "satellite_left";

static constexpr uint32_t kSampleRate = 48000;
static constexpr uint32_t kJitterTargetMs = 30;
static constexpr uint32_t kDelayMs = 15;
static constexpr size_t kJitterCapacity = kJitterTargetMs * kSampleRate / 1000;

// Platform-объекты
static IEspNow* g_espnow = nullptr;
static II2s*    g_i2s    = nullptr;

// DSP-объекты core/
static JitterBuffer g_jitter{kJitterCapacity};
static DelayLine    g_delay{kMaxDelayMs, kSampleRate};
static VolumeControl g_volume(0.05f);

// Состояние
static bool g_i2sOn = false;
static bool g_online = false;
static uint32_t g_lastSeenMs = 0;
static uint32_t g_heartbeatsRx = 0;
static uint32_t g_audioOutLastMs = 0;
static uint32_t g_lastHeartbeatMs = 0;
static constexpr uint32_t kHeartbeatIntervalMs = 2000;

// Коллбек приёма ESP-NOW
static void onEspNowPacket(const uint8_t* data, size_t len, const MacAddr& src) {
    if (len < sizeof(AudioPacketHeader)) return;
    AudioPacketHeader hdr;
    memcpy(&hdr, data, sizeof(AudioPacketHeader));
    if (hdr.magic != kPacketMagic) return;

    // Только аудио-пакеты (не discovery/heartbeat запросы)
    if (hdr.flags & kFlagDiscoveryRequest) return;

    const uint8_t* payload = nullptr;
    size_t payloadSize = 0;
    if (!parsePacket(data, len, hdr, payload, payloadSize)) return;

    uint32_t nowMs = millis();
    g_lastSeenMs = nowMs;
    g_heartbeatsRx++;
    g_online = true;

    // Дрейф-коррекция: корректируем target level джиттер-буфера
    // (упрощённо — без полного DriftCorrector на этом этапе)

    // Push PCM payload в jitter buffer
    size_t samples = payloadSize / sizeof(int16_t);
    g_jitter.push(payload, samples);
}

void satellite_app_init(int side) {
    (void)side;

    // Platform-объекты
    g_espnow = create_espnow();
    g_i2s    = create_i2s();

    // Jitter buffer
    g_jitter.setTargetMs(kJitterTargetMs, kSampleRate);

    // Delay line
    g_delay.setDelayMs(kDelayMs);

    // ESP-NOW
    g_espnow->begin();
    g_espnow->add_peer({0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0x00}, true); // мастер
    g_espnow->on_recv([](const uint8_t* data, size_t len, const MacAddr& src) {
        onEspNowPacket(data, len, src);
    });

    // I2S
    I2sPins pins{5, 4, 6}; // BCK=5, WS=4, DATA=6 (из конфига)
    I2sConfig icfg{kSampleRate, 16, 1, true};
    g_i2s->init(pins, icfg);
    g_i2sOn = g_i2s->is_initialized();

    Logger::info(TAG, "satellite_app_init complete");
}

void satellite_app_loop(void) {
    esp_task_wdt_reset();

    g_espnow->poll();

    uint32_t nowMs = millis();

    // Аудио-вывод из jitter buffer
    if (g_i2sOn) {
        uint32_t elapsed = nowMs - g_audioOutLastMs;
        if (elapsed > 100) elapsed = 100;
        g_audioOutLastMs = nowMs;
        uint32_t samplesBudget = elapsed * kSampleRate / 1000u;

        constexpr size_t kI2sChunk = 128;
        int16_t buf[kI2sChunk];
        while (samplesBudget > 0) {
            size_t chunk = samplesBudget > kI2sChunk ? kI2sChunk : samplesBudget;
            for (size_t i = 0; i < chunk; i++) {
                int16_t s = 0;
                g_jitter.pop(s);
                s = g_delay.process(s);
                s = g_volume.process(s);
                buf[i] = s;
            }
            g_i2s->write(buf, chunk);
            samplesBudget -= chunk;
        }
    }

    // Heartbeat-ответ мастеру (keepalive)
    if (g_online && nowMs - g_lastHeartbeatMs >= kHeartbeatIntervalMs) {
        g_lastHeartbeatMs = nowMs;
        uint8_t pkt[16];
        AudioPacketHeader hdr = {};
        hdr.magic = kPacketMagic;
        hdr.protocolVersion = kProtocolVersion;
        hdr.flags = kFlagDiscoveryResponse;
        hdr.channel = 0x01; // left
        hdr.sampleFormat = kSampleFormatInt16;
        hdr.payloadLength = 0;
        hdr.timestampMs = nowMs;
        hdr.packetId = 0;
        memcpy(pkt, &hdr, sizeof(hdr));
        g_espnow->send_broadcast(pkt, sizeof(AudioPacketHeader));
    }

    delay(10);
}
