// codec_test.cpp — host-тест кодека protocol/codec (Этап 1).
// Проверяет round-trip encode/decode + побайтовое совпадение с golden-векторами.
// Golden-векторы совпадают с выводом старого кода (audio_packet.h / udp_audio_packet.h).

#include <cstdio>
#include <cstring>
#include <cstdint>
#include <vector>

#include "../../protocol/codec/packet.hpp"
#include "../../protocol/codec/codec.hpp"

using namespace audio21::protocol;

static int g_failures = 0;

#define CHECK(cond, msg) do { \
    if (!(cond)) { printf("FAIL: %s (%s:%d)\n", msg, __FILE__, __LINE__); g_failures++; } \
} while (0)

// ---------------------------------------------------------------------------
// Golden-векторы: ожидаемые hex-дампы заголовков, собранных старым кодом.
// ---------------------------------------------------------------------------

// AudioPacket: magic=0x2151, ver=1, flags=0, ts=12345, id=7, ch=left, fmt=int16,
// payload=[100,-200,300,-400] (int16)
// Заголовок (16 байт): 51 21 01 00 39 30 00 00 07 00 00 00 01 00 08 00
// Payload (8 байт):    64 00 38 FF 2C 01 70 FE
static const uint8_t kGoldenAudioPacket[] = {
    0x51, 0x21, 0x01, 0x00, 0x39, 0x30, 0x00, 0x00,
    0x07, 0x00, 0x00, 0x00, 0x01, 0x00, 0x08, 0x00,
    0x64, 0x00, 0x38, 0xFF, 0x2C, 0x01, 0x70, 0xFE,
};

// HeartbeatPacket: magic=0x2151, ver=1, flags=0x08 (discovery resp), ts=1000, id=42,
// ch=right, fmt=int16, payloadLength=0
// Заголовок (16 байт): 51 21 01 08 E8 03 00 00 2A 00 00 00 02 00 00 00
static const uint8_t kGoldenHeartbeatPacket[] = {
    0x51, 0x21, 0x01, 0x08, 0xE8, 0x03, 0x00, 0x00,
    0x2A, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
};

// UdpAudioHeader (unauth): magic=0xA210, ver=1, flags=0x02 (keyframe), seq=42,
// ts=96000, rate=48000, ch=2, bits=16, payload=16 байт
// Заголовок (18 байт): 10 A2 01 02 2A 00 00 00 00 77 01 00 80 BB 02 10 10 00
static const uint8_t kGoldenUdpPacket[] = {
    0x10, 0xA2, 0x01, 0x02,
    0x2A, 0x00, 0x00, 0x00,
    0x00, 0x77, 0x01, 0x00,
    0x80, 0xBB, 0x02, 0x10,
    0x10, 0x00,
};

// ---------------------------------------------------------------------------
// Тесты
// ---------------------------------------------------------------------------

static void testAudioPacketRoundTrip() {
    printf("== testAudioPacketRoundTrip ==\n");

    int16_t pcm[4] = {100, -200, 300, -400};
    uint8_t buf[kAudioMaxPacketSize];

    size_t sz = encodeAudioPacket(buf, sizeof(buf), kChannelLeft, kSampleFormatInt16,
                                   pcm, sizeof(pcm), 12345, 7);
    CHECK(sz == 24, "размер аудио-пакета = 24 байта");
    CHECK(std::memcmp(buf, kGoldenAudioPacket, sz) == 0, "pobайтовое совпадение с golden-вектором");

    AudioPacket hdr;
    const uint8_t* payload;
    size_t payloadSize;
    CHECK(decodeAudioPacket(buf, sz, hdr, payload, payloadSize), "пакет парсится");
    CHECK(hdr.magic == kAudioMagic, "magic корректен");
    CHECK(hdr.protocolVersion == kProtocolVersion, "версия корректна");
    CHECK(hdr.flags == 0, "флаги = 0");
    CHECK(hdr.timestampMs == 12345, "timestamp корректен");
    CHECK(hdr.packetId == 7, "packetId корректен");
    CHECK(hdr.channel == kChannelLeft, "канал left");
    CHECK(hdr.sampleFormat == kSampleFormatInt16, "формат int16");
    CHECK(hdr.payloadLength == 8, "payload = 8 байт");
    CHECK(payloadSize == 8, "payloadSize = 8");
    CHECK(std::memcmp(payload, pcm, 8) == 0, "payload совпадает");
}

static void testAudioPacketGoldenFloat32() {
    printf("== testAudioPacketGoldenFloat32 ==\n");

    float fdata[2] = {0.5f, -0.25f};
    uint8_t buf[kAudioMaxPacketSize];

    size_t sz = encodeAudioPacket(buf, sizeof(buf), kChannelRight, kSampleFormatFloat32,
                                   fdata, sizeof(fdata), 1, 2);
    CHECK(sz == 24, "размер float32 аудио-пакета = 24 байта");

    AudioPacket hdr;
    const uint8_t* payload;
    size_t payloadSize;
    CHECK(decodeAudioPacket(buf, sz, hdr, payload, payloadSize), "float32 пакет парсится");
    CHECK(hdr.channel == kChannelRight, "канал right");
    CHECK(hdr.sampleFormat == kSampleFormatFloat32, "формат float32");
    CHECK(hdr.payloadLength == 8, "payload = 8 байт");
    CHECK(std::memcmp(payload, fdata, 8) == 0, "payload совпадает");
}

static void testAudioPacketEdgeCases() {
    printf("== testAudioPacketEdgeCases ==\n");

    uint8_t buf[kAudioMaxPacketSize];
    int16_t pcm[4] = {100, -200, 300, -400};

    // Маленький буфер.
    uint8_t tiny[5];
    CHECK(encodeAudioPacket(tiny, sizeof(tiny), kChannelLeft, kSampleFormatInt16,
                            pcm, 8, 0, 0) == 0,
          "маленький буфер → сборка не удаётся");

    // Payload > 234.
    CHECK(encodeAudioPacket(buf, sizeof(buf), kChannelLeft, kSampleFormatInt16,
                            nullptr, 235, 0, 0) == 0,
          "payload > 234 → сборка не удаётся");

    // Битый magic.
    int16_t pcm2[2] = {1, 2};
    size_t sz = encodeAudioPacket(buf, sizeof(buf), kChannelLeft, kSampleFormatInt16,
                                   pcm2, 4, 0, 0);
    buf[0] = 0x00;
    AudioPacket hdr;
    const uint8_t* payload;
    size_t payloadSize;
    CHECK(!decodeAudioPacket(buf, sz, hdr, payload, payloadSize), "битый magic отклоняется");

    // Короткий буфер.
    CHECK(!decodeAudioPacket(buf, 10, hdr, payload, payloadSize), "короткий буфер отклоняется");
}

static void testHeartbeatPacketRoundTrip() {
    printf("== testHeartbeatPacketRoundTrip ==\n");

    uint8_t buf[kAudioMaxPacketSize];
    size_t sz = encodeHeartbeatPacket(buf, sizeof(buf), 1000, 42, kChannelRight);
    CHECK(sz == 16, "размер heartbeat-пакета = 16 байт");
    CHECK(std::memcmp(buf, kGoldenHeartbeatPacket, sz) == 0, "pobайтовое совпадение с golden-вектором heartbeat");

    HeartbeatPacket hdr;
    CHECK(decodeHeartbeatPacket(buf, sz, hdr), "heartbeat парсится");
    CHECK(hdr.magic == kAudioMagic, "magic корректен");
    CHECK(hdr.protocolVersion == kProtocolVersion, "версия корректна");
    CHECK((hdr.flags & kFlagDiscoveryResp) != 0, "флаг discovery response");
    CHECK(hdr.timestampMs == 1000, "timestamp корректен");
    CHECK(hdr.packetId == 42, "packetId корректен");
    CHECK(hdr.channel == kChannelRight, "канал right");
    CHECK(hdr.payloadLength == 0, "payload = 0");

    // Битый magic.
    buf[0] = 0x00;
    CHECK(!decodeHeartbeatPacket(buf, sz, hdr), "битый magic отклоняется");

    // Не heartbeat (нет флага discovery resp).
    buf[0] = 0x51; buf[1] = 0x21;
    buf[3] = 0x00; // нет флага discovery resp
    CHECK(!decodeHeartbeatPacket(buf, sz, hdr), "не-heartbeat отклоняется");

    // Ненулевой payload.
    buf[3] = 0x08;
    buf[14] = 0x01; // payloadLength = 1
    CHECK(!decodeHeartbeatPacket(buf, sz, hdr), "ненулевой payload отклоняется");
}

static void testUdpPacketRoundTripUnauth() {
    printf("== testUdpPacketRoundTripUnauth ==\n");

    int16_t upcm[8] = {100, -200, 300, -400, 500, -600, 700, -800};
    uint8_t ubuf[kUdpMaxPacketSize];

    size_t usz = encodeUdpPacket(ubuf, sizeof(ubuf), 42, 96000, 48000, 2, 16,
                                  upcm, sizeof(upcm), kUdpFlagKeyframe);
    CHECK(usz == 34, "размер UDP-пакета = 18 + 16 байт");
    CHECK(std::memcmp(ubuf, kGoldenUdpPacket, 18) == 0, "pobайтовое совпадение с golden-вектором UDP (заголовок)");
    CHECK(std::memcmp(ubuf + 18, upcm, 16) == 0, "UDP payload совпадает");

    UdpAudioHeader uhdr;
    const uint8_t* upayload;
    size_t upayloadSize;
    CHECK(decodeUdpPacket(ubuf, usz, uhdr, upayload, upayloadSize), "UDP-пакет парсится");
    CHECK(uhdr.magic == kUdpMagic, "UDP magic корректен");
    CHECK(uhdr.protocolVersion == kUdpProtocolVersion, "UDP версия корректна");
    CHECK((uhdr.flags & kUdpFlagKeyframe) != 0, "флаг keyframe сохранён");
    CHECK(uhdr.sequence == 42, "sequence корректен");
    CHECK(uhdr.timestampSamples == 96000, "timestamp_samples корректен");
    CHECK(uhdr.sampleRate == 48000, "sample_rate корректен");
    CHECK(uhdr.channels == 2, "channels = 2");
    CHECK(uhdr.bitsPerSample == 16, "bits_per_sample = 16");
    CHECK(upayloadSize == 16, "UDP payload = 16 байт");
    CHECK(std::memcmp(upayload, upcm, sizeof(upcm)) == 0, "UDP payload совпадает");
}

static void testUdpPacketEmptyPayload() {
    printf("== testUdpPacketEmptyPayload ==\n");

    uint8_t ubuf[kUdpMaxPacketSize];
    size_t usz = encodeUdpPacket(ubuf, sizeof(ubuf), 43, 0, 48000, 2, 16,
                                  nullptr, 0, kUdpFlagEndOfStream);
    CHECK(usz == 18, "UDP-пакет без payload = 18 байт");

    UdpAudioHeader uhdr;
    const uint8_t* upayload;
    size_t upayloadSize;
    CHECK(decodeUdpPacket(ubuf, usz, uhdr, upayload, upayloadSize), "пустой UDP-пакет парсится");
    CHECK((uhdr.flags & kUdpFlagEndOfStream) != 0, "флаг end-of-stream сохранён");
    CHECK(upayloadSize == 0, "UDP payload = 0 байт");
}

static void testUdpPacketEdgeCases() {
    printf("== testUdpPacketEdgeCases ==\n");

    uint8_t ubuf[kUdpMaxPacketSize];
    int16_t upcm[8] = {100, -200, 300, -400, 500, -600, 700, -800};

    // Маленький буфер.
    uint8_t utiny[10];
    CHECK(encodeUdpPacket(utiny, sizeof(utiny), 0, 0, 48000, 2, 16, upcm, 16, 0) == 0,
          "маленький буфер → UDP-сборка не удаётся");

    // Payload > 1200.
    CHECK(encodeUdpPacket(ubuf, sizeof(ubuf), 0, 0, 48000, 2, 16, nullptr, 1201, 0) == 0,
          "payload > 1200 → UDP-сборка не удаётся");

    // Битый magic.
    size_t usz = encodeUdpPacket(ubuf, sizeof(ubuf), 0, 0, 48000, 2, 16, upcm, 16, 0);
    ubuf[0] = 0x00;
    UdpAudioHeader uhdr;
    const uint8_t* upayload;
    size_t upayloadSize;
    CHECK(!decodeUdpPacket(ubuf, usz, uhdr, upayload, upayloadSize), "битый UDP magic отклоняется");

    // Короткий буфер.
    CHECK(!decodeUdpPacket(ubuf, 10, uhdr, upayload, upayloadSize), "короткий UDP-буфер отклоняется");

    // bitsPerSample != 16.
    usz = encodeUdpPacket(ubuf, sizeof(ubuf), 0, 0, 48000, 2, 8, upcm, 16, 0);
    CHECK(decodeUdpPacket(ubuf, usz, uhdr, upayload, upayloadSize) == false,
          "bitsPerSample != 16 отклоняется");
}

static void testUdpPacketAuthenticated() {
    printf("== testUdpPacketAuthenticated ==\n");

    const uint8_t authKey[] = "test-auth-key-1234"; // 18 байт
    int16_t upcm[8] = {100, -200, 300, -400, 500, -600, 700, -800};
    uint8_t ubuf[kUdpMaxPacketSize];

    // Сборка аутентифицированного пакета (0xA211 + HMAC).
    size_t asz = encodeUdpPacketAuthenticated(ubuf, sizeof(ubuf), authKey, sizeof(authKey) - 1,
                                              100, 48000, 48000, 2, 16,
                                              upcm, sizeof(upcm), kUdpFlagKeyframe);
    CHECK(asz == 18 + 16 + 8, "размер аутентифицированного UDP-пакета = 18 + 16 + 8 байт");
    CHECK(ubuf[0] == (kUdpMagicAuthenticated & 0xFF), "магия 0xA211 (младший байт)");
    CHECK(ubuf[1] == (kUdpMagicAuthenticated >> 8), "магия 0xA211 (старший байт)");

    // Разбор с правильным ключом → Authenticated.
    UdpAudioHeader uhdr;
    const uint8_t* upayload;
    size_t upayloadSize;
    auto ar = decodeUdpPacketAuthenticated(ubuf, asz, authKey, sizeof(authKey) - 1,
                                            uhdr, upayload, upayloadSize);
    CHECK(ar == UdpAuthResult::Authenticated, "правильный ключ → Authenticated");
    CHECK(uhdr.magic == kUdpMagicAuthenticated, "магия аутентифицированного пакета");
    CHECK(uhdr.sequence == 100, "sequence сохранён");
    CHECK(upayloadSize == 16, "payload = 16 байт");
    CHECK(std::memcmp(upayload, upcm, sizeof(upcm)) == 0, "payload совпадает");

    // Разбор с неправильным ключом → Invalid.
    const uint8_t wrongKey[] = "wrong-auth-key-1234";
    ar = decodeUdpPacketAuthenticated(ubuf, asz, wrongKey, sizeof(wrongKey) - 1,
                                       uhdr, upayload, upayloadSize);
    CHECK(ar == UdpAuthResult::Invalid, "неправильный ключ → Invalid");

    // Разбор без ключа → Invalid (ключ обязателен для 0xA211).
    ar = decodeUdpPacketAuthenticated(ubuf, asz, nullptr, 0, uhdr, upayload, upayloadSize);
    CHECK(ar == UdpAuthResult::Invalid, "без ключа → Invalid");

    // Испорченный HMAC → Invalid.
    asz = encodeUdpPacketAuthenticated(ubuf, sizeof(ubuf), authKey, sizeof(authKey) - 1,
                                        100, 48000, 48000, 2, 16,
                                        upcm, sizeof(upcm), kUdpFlagKeyframe);
    uint8_t* hmacPtr = ubuf + 18 + 16;
    hmacPtr[0] ^= 0xFF;
    ar = decodeUdpPacketAuthenticated(ubuf, asz, authKey, sizeof(authKey) - 1,
                                       uhdr, upayload, upayloadSize);
    CHECK(ar == UdpAuthResult::Invalid, "испорченный HMAC → Invalid");
}

static void testUdpPacketUnauthStillWorks() {
    printf("== testUdpPacketUnauthStillWorks ==\n");

    int16_t upcm[8] = {100, -200, 300, -400, 500, -600, 700, -800};
    uint8_t ubuf[kUdpMaxPacketSize];

    // Неаутентифицированный пакет (0xA210) без ключа → Unauthenticated.
    size_t usz = encodeUdpPacket(ubuf, sizeof(ubuf), 200, 48000, 48000, 2, 16,
                                  upcm, sizeof(upcm), 0);
    UdpAudioHeader uhdr;
    const uint8_t* upayload;
    size_t upayloadSize;
    auto ar = decodeUdpPacketAuthenticated(ubuf, usz, nullptr, 0, uhdr, upayload, upayloadSize);
    CHECK(ar == UdpAuthResult::Unauthenticated, "0xA210 без ключа → Unauthenticated");
    CHECK(uhdr.magic == kUdpMagic, "магия 0xA210");
}

int main() {
    printf("== codec_test — кодект протокола audio21 ==\n\n");

    testAudioPacketRoundTrip();
    testAudioPacketGoldenFloat32();
    testAudioPacketEdgeCases();
    testHeartbeatPacketRoundTrip();
    testUdpPacketRoundTripUnauth();
    testUdpPacketEmptyPayload();
    testUdpPacketEdgeCases();
    testUdpPacketAuthenticated();
    testUdpPacketUnauthStillWorks();

    if (g_failures) {
        printf("\nИТОГ: %d ПРОВАЛОВ\n", g_failures);
        return 1;
    }
    printf("\nИТОГ: ВСЕ ТЕСТЫ ПРОЙДЕНЫ\n");
    return 0;
}
