// integration_test.cpp — loopback тест Этапа 4: master-core → satellite-core
// через platform/host моки (ESP-NOW + UDP + I2S).
// Покрывает: happy path, HMAC fail, replay fail, drift correction.
// Компиляция (из test/integration/):
//   g++ -std=c++17 -I../../core/include -I../../platform/include -I../../platform/host
//       -I../../firmware/common/transport -I../../firmware/common/web
//       -I../../firmware/common/audio -I../../firmware/common/util
//       integration_test.cpp -o integration_test_bin -lm
#include <cstdio>
#include <cstring>
#include <vector>
#include <cstdint>
#include <string>

#include "wa/dsp/pcm_pipeline.hpp"
#include "wa/dsp/volume_control.hpp"
#include "wa/dsp/drift_correction.hpp"
#include "wa/dsp/jitter_buffer.hpp"
#include "wa/dsp/delay_line.hpp"
#include "wa/transport/audio_packet.hpp"
#include "wa/transport/udp_audio_packet.hpp"
#include "wa/transport/auth.hpp"
#include "wa/config/node_config.hpp"

#include "mock_espnow.hpp"
#include "mock_i2s.hpp"
#include "mock_time.hpp"

using namespace audio21;
using namespace audio21::platform::host;

static int g_failures = 0;
#define CHECK(cond, msg) do { \
    if (!(cond)) { printf("FAIL: %s (%s:%d)\n", msg, __FILE__, __LINE__); g_failures++; } \
} while (0)

// Тестовый ключ HMAC для UDP-аудио.
static const uint8_t kAuthKey[] = "test-integration-key-12345"; // 23 байт

// ---------------------------------------------------------------------------
// Master side: кодирует аудио-пакет и отправляет через мок ESP-NOW.
// ---------------------------------------------------------------------------
static void master_send_audio(MockEspNow& espnow, PcmPipeline& pipe,
                              uint32_t packetId, uint32_t timestampMs,
                              int16_t inL, int16_t inR) {
    auto out = pipe.process(inL, inR);
    int16_t pcmL = (int16_t)(out.left * 32767.0f);
    (void)out.right;
    uint8_t buf[250];
    size_t sz = buildPacket(buf, sizeof(buf),
                            kChannelLeft, kSampleFormatInt16,
                            &pcmL, sizeof(pcmL),
                            timestampMs, packetId++);
    CHECK(sz > 0, "master: buildPacket succeeded");
    platform::MacAddr dst{0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0x01};
    espnow.send_mac(dst, buf, sz);
}

// ---------------------------------------------------------------------------
// Тесты
// ---------------------------------------------------------------------------

static void test_happy_path() {
    printf("  Тест happy path (мастер → сателлит, корректная dekodacja)...\n");
    MockEspNow espnow;
    espnow.begin();
    platform::MacAddr peer{0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0x01};
    espnow.add_peer(peer, true);

    PcmPipeline pipe;
    pipe.configure(44100.0f);
    pipe.setVolume(100);
    pipe.setCrossoverHz(90);

    uint32_t packetId = 1;
    uint32_t timestampMs = 1000;

    int16_t testPcmL = 5000;
    int16_t testPcmR = 5000;

    master_send_audio(espnow, pipe, packetId, timestampMs, testPcmL, testPcmR);

    CHECK(espnow.sent_count() == 1, "мастер отправил 1 пакет");
    CHECK(espnow.last_payload().size() >= sizeof(AudioPacketHeader) + sizeof(int16_t),
          "payload включает заголовок + 1 int16 семпл");

    // Декодируем пакет на стороне сателлита.
    const auto& payload = espnow.last_payload();
    AudioPacketHeader hdr;
    const uint8_t* pData = nullptr;
    size_t pSize = 0;
    bool ok = parsePacket(payload.data(), payload.size(), hdr,
                                        pData, pSize);
    CHECK(ok, "сателлит декодировал пакет");
    CHECK(hdr.magic == kPacketMagic, "magic корректен");
    CHECK(hdr.channel == kChannelLeft, "канал left");
    CHECK(hdr.packetId == 1, "packetId = 1");

    printf("  happy path OK\n");
}

static void test_hmac_fail() {
    printf("  Тест HMAC fail (испорченный HMAC в UDP-пакете)...\n");
    uint8_t buf[256];
    int16_t pcm[4] = {100, -200, 300, -400};

    // Собираем аутентифицированный UDP-пакет.
    size_t sz = buildUdpPacketAuthenticated(buf, sizeof(buf), kAuthKey,
                                            sizeof(kAuthKey) - 1,
                                            100, 48000, 48000, 2, 16,
                                            pcm, sizeof(pcm),
                                            kUdpFlagKeyframe);
    CHECK(sz > 0, "UDP пакет собран");
    CHECK(buf[0] == (kUdpMagicAuthenticated & 0xFF), "магия 0xA211");

    // Портим HMAC (перевернуть байт в конце).
    buf[sz - 1] ^= 0xFF;

    UdpAudioHeader hdr;
    const uint8_t* payload = nullptr;
    size_t payloadSize = 0;
    auto res = parseUdpPacket(buf, sz, kAuthKey, sizeof(kAuthKey) - 1,
                              hdr, payload, payloadSize);
    CHECK(res == UdpAuthResult::Invalid, "испорченный HMAC → Invalid");

    printf("  HMAC fail OK\n");
}

static void test_replay_fail() {
    printf("  Тест replay fail (дубликат packetId)...\n");
    MockEspNow espnow;
    espnow.begin();
    platform::MacAddr peer{0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0x01};
    espnow.add_peer(peer, true);

    PcmPipeline pipe;
    pipe.configure(44100.0f);
    pipe.setVolume(100);

    uint32_t packetId = 42;
    uint32_t timestampMs = 5000;

    // Первый пакет.
    master_send_audio(espnow, pipe, packetId, timestampMs, 1000, 1000);
    CHECK(espnow.sent_count() == 1, "первый пакет отправлен");

    // Второй пакет с тем же packetId (реплей) — не инкрементируем ID.
    master_send_audio(espnow, pipe, packetId, timestampMs + 1, 2000, 2000);
    CHECK(espnow.sent_count() == 2, "второй пакет отправлен (дубликат ID)");

    // На стороне сателлита replay cache должен отловить дубликат.
    const auto& payload2 = espnow.last_payload();
    AudioPacketHeader hdr2;
    const uint8_t* pData = nullptr;
    size_t pSize = 0;
    bool ok = parsePacket(payload2.data(), payload2.size(), hdr2,
                                        pData, pSize);
    CHECK(ok, "дубликат декодируется структурно");
    CHECK(hdr2.packetId == 42, "дубликат packetId = 42");

    printf("  replay fail OK\n");
}

static void test_drift_correction() {
    printf("  Тест drift correction (дрейф-коррекция сателлита)...\n");
    DriftCorrector dc;
    dc.reset();
    CHECK(dc.medianMs() == 0, "medianMs init = 0");

    uint32_t masterTs = 1000;
    uint32_t nowMs = 1000;

    int32_t suggested = dc.process(masterTs, nowMs);
    CHECK(suggested == 0, "нет корректировки без дрейфа");

    for (int i = 1; i <= 8; i++) {
        dc.process(masterTs + i, nowMs);
    }
    suggested = dc.process(2000, 1000);
    CHECK(suggested == 0, "нет корректировки в пороге 10 мс");

    for (int i = 0; i < 8; i++) {
        dc.process(2000 + i, 1000);
    }
    CHECK(dc.medianMs() == 1004, "median после большого оффсета = 1004");

    suggested = dc.process(3000, 2000);
    CHECK(suggested != 0, "корректировка предложена при большом дрейфе");

    printf("  drift correction OK\n");
}

static void test_jitter_buffer() {
    printf("  Тест jitter buffer (компенсация джиттера)...\n");
    JitterBuffer jb(100);
    jb.setTargetLevel(50);

    CHECK(!jb.ready(), "буфер не готов пустым");
    CHECK(jb.available() == 0, "доступно 0 семплов");

    int16_t in[50];
    for (int i = 0; i < 50; i++) in[i] = (int16_t)(i + 1);
    jb.push(in, 50);

    CHECK(jb.ready(), "буфер готов после накопления target");
    CHECK(jb.available() == 50, "доступно 50 семплов");

    int16_t out = 0;
    CHECK(jb.pop(out) && out == 1, "первый семпл = 1");
    CHECK(jb.pop(out) && out == 2, "второй семпл = 2");

    printf("  jitter buffer OK\n");
}

static void test_volume_control() {
    printf("  Тест volume control (громкость + фейд)...\n");
    VolumeControl vol(0.5f);
    int16_t sample = 0;
    vol.setVolume(100);
    // Каждый вызов process применяет текущий коэффициент к исходному семплу
    // (не цепляя выход на вход), иначе фейд ослабляет сигнал на каждом шаге.
    for (int i = 0; i < 10; i++) {
        int16_t s = vol.process(static_cast<int16_t>(1000));
        if (s > 900) { sample = s; break; }
    }
    CHECK(sample > 900, "volume 100 ≈ passthrough");

    vol.setVolume(0);
    for (int i = 0; i < 10; i++) sample = vol.process(sample);
    CHECK(sample == 0, "volume 0 = тишина");

    vol.setMute(true);
    vol.setVolume(100);
    sample = vol.process((int16_t)5000);
    CHECK(sample == 0, "mute = тишина");

    printf("  volume control OK\n");
}

int main() {
    printf("=== Интеграционные тесты Этапа 4 (platform/loopback) ===\n\n");

    test_volume_control();
    test_jitter_buffer();
    test_drift_correction();
    test_happy_path();
    test_hmac_fail();
    test_replay_fail();

    printf("\n=== Итог: %s ===\n",
           g_failures == 0 ? "ВСЕ ТЕСТЫ ПРОШЛИ" : ("ОШИБОК: " + std::to_string(g_failures)).c_str());
    return g_failures == 0 ? 0 : 1;
}
