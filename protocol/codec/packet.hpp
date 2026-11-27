// packet.hpp — структуры пакетов протокола audio21 (wire-формат).
// Header-only, чистый C++17, без зависимостей от Arduino/ESP-IDF.
// Бинарный layout идентичен существующим audio_packet.h / udp_audio_packet.h.
//
// См. protocol/audio21.proto.md для полной спецификации.

#pragma once

#include <cstdint>
#include <cstddef>
#include <cstring>

namespace audio21::protocol {

// ---------------------------------------------------------------------------
// Типы пакетов
// ---------------------------------------------------------------------------

enum class PacketType : uint8_t {
    Audio      = 0x00,  // аудио-фрейм PCM (мастер → сателлит)
    Heartbeat  = 0x01,  // discovery-response / keepalive (сателлит → мастер)
    Discovery  = 0x02,  // discovery-запрос (мастер → broadcast)
    Control    = 0x03,  // управляющая команда
};

// ---------------------------------------------------------------------------
// Флазы заголовка (общие для обоих форматов)
// ---------------------------------------------------------------------------

constexpr uint8_t kFlagEof             = 0x01;  // конец потока
constexpr uint8_t kFlagKeyframe        = 0x02;  // ключевой кадр
constexpr uint8_t kFlagDiscoveryReq    = 0x04;  // discovery-запрос (broadcast)
constexpr uint8_t kFlagDiscoveryResp   = 0x08;  // discovery-ответ (unicast)

// ---------------------------------------------------------------------------
// Магические константы и версии
// ---------------------------------------------------------------------------

constexpr uint16_t kAudioMagic         = 0x2151;  // мастер → сателлит
constexpr uint8_t  kProtocolVersion    = 1;

constexpr uint16_t kUdpMagic           = 0xA210;  // смартфон → мастер (неаут.)
constexpr uint16_t kUdpMagicAuthenticated = 0xA211; // с аутентификацией (HMAC)
constexpr uint8_t  kUdpProtocolVersion = 1;

// ---------------------------------------------------------------------------
// Каналы и форматы семплов (AudioPacket)
// ---------------------------------------------------------------------------

constexpr uint8_t kChannelLeft  = 0x01;
constexpr uint8_t kChannelRight = 0x02;

constexpr uint8_t kSampleFormatInt16  = 0x00;
constexpr uint8_t kSampleFormatFloat32 = 0x01;

// ---------------------------------------------------------------------------
// Предельные размеры
// ---------------------------------------------------------------------------

constexpr size_t kAudioHeaderSize    = 16;   // sizeof(AudioPacketHeader)
constexpr size_t kAudioMaxPayload    = 234;  // ESP-NOW MTU 250 − 16
constexpr size_t kAudioMaxPacketSize = kAudioHeaderSize + kAudioMaxPayload; // 250

constexpr size_t kUdpHeaderSize      = 18;   // sizeof(UdpAudioHeader)
constexpr size_t kUdpMaxPayload      = 1200; // MTU-safe
constexpr size_t kUdpAuthHmacSize    = 8;    // усечённый HMAC-SHA256 (8 байт)
constexpr size_t kUdpMaxPacketSize   = kUdpHeaderSize + kUdpMaxPayload;

// ---------------------------------------------------------------------------
// AudioPacket — заголовок пакета мастер → сателлит (ESP-NOW / UDP)
// Layoutidentчен audio_packet.h::AudioPacketHeader.
// ---------------------------------------------------------------------------

struct __attribute__((packed)) AudioPacket {
    uint16_t magic;          // kAudioMagic = 0x2151
    uint8_t  protocolVersion;// kProtocolVersion = 1
    uint8_t  flags;          // см. kFlag* выше
    uint32_t timestampMs;    // метка времени источника (ms)
    uint32_t packetId;       // монотонный счётчик пакетов
    uint8_t  channel;        // kChannelLeft / kChannelRight
    uint8_t  sampleFormat;   // kSampleFormatInt16 / kSampleFormatFloat32
    uint16_t payloadLength;  // байт полезной нагрузки
    // payload[payloadLength] следует за заголовком
};

static_assert(sizeof(AudioPacket) == 16, "AudioPacket must be 16 bytes");

// ---------------------------------------------------------------------------
// HeartbeatPacket — пустой аудио-пакет с флагом discovery-ответ
// Используется сателлитами для keepalive (каждые 2000 мс).
// ---------------------------------------------------------------------------

struct __attribute__((packed)) HeartbeatPacket {
    uint16_t magic;          // kAudioMagic = 0x2151
    uint8_t  protocolVersion;// kProtocolVersion = 1
    uint8_t  flags;          // kFlagDiscoveryResp | (возможно) kFlagKeyframe
    uint32_t timestampMs;    // метка времени
    uint32_t packetId;       // монотонный счётчик
    uint8_t  channel;        // канал сателлита
    uint8_t  sampleFormat;   // kSampleFormatInt16 (payload пуст)
    uint16_t payloadLength;  // всегда 0
};

static_assert(sizeof(HeartbeatPacket) == 16, "HeartbeatPacket must be 16 bytes");

// ---------------------------------------------------------------------------
// UdpAudioHeader — заголовок UDP-пакета смартфон → мастер
// Layout identчен udp_audio_packet.h::UdpAudioHeader.
// ---------------------------------------------------------------------------

struct __attribute__((packed)) UdpAudioHeader {
    uint16_t magic;            // kUdpMagic (0xA210) или kUdpMagicAuthenticated (0xA211)
    uint8_t  protocolVersion;  // kUdpProtocolVersion = 1
    uint8_t  flags;            // kUdpFlagEndOfStream / kUdpFlagKeyframe
    uint32_t sequence;         // монотонный счётчик пакетов
    uint32_t timestampSamples; // счётчик сэмплов источника
    uint16_t sampleRate;       // частота дискретизации (Гц)
    uint8_t  channels;         // количество каналов
    uint8_t  bitsPerSample;    // бит на сэмпл (16)
    uint16_t payloadLength;    // байт PCM payload
    // payload[payloadLength] следует за заголовком
    // Для 0xA211: после payload идут 8 байт HMAC-SHA256
};

static_assert(sizeof(UdpAudioHeader) == 18, "UdpAudioHeader must be 18 bytes");

// ---------------------------------------------------------------------------
// Флаги UDP-пакета
// ---------------------------------------------------------------------------

constexpr uint8_t kUdpFlagEndOfStream = 0x01;
constexpr uint8_t kUdpFlagKeyframe    = 0x02;

// ---------------------------------------------------------------------------
// Результат валидации UDP-аутентификации
// ---------------------------------------------------------------------------

enum class UdpAuthResult : uint8_t {
    Unauthenticated,  // магия 0xA210 — принят без проверки (обратная совместимость)
    Authenticated,    // магия 0xA211, HMAC верный
    Invalid,          // магия 0xA211, HMAC неверный — отбросить
};

// ---------------------------------------------------------------------------
// HMAC-SHA256 (RFC 2104), минимальная реализация без внешних библиотек.
// Совместима с web/auth.h::hmacSha256 — используется одинаковый алгоритм.
// ---------------------------------------------------------------------------

class Sha256 {
public:
    void init() {
        h[0] = 0x6a09e667; h[1] = 0xbb67ae85; h[2] = 0x3c6ef372; h[3] = 0xa54ff53a;
        h[4] = 0x510e527f; h[5] = 0x9b05688c; h[6] = 0x1f83d9ab; h[7] = 0x5be0cd19;
        len = 0;
        buflen = 0;
    }

    void update(const void* data, size_t n) {
        const uint8_t* p = static_cast<const uint8_t*>(data);
        len += n;
        while (n > 0) {
            size_t take = 64 - buflen;
            if (take > n) take = n;
            std::memcpy(buf + buflen, p, take);
            buflen += take;
            p += take;
            n -= take;
            if (buflen == 64) {
                transform(buf);
                buflen = 0;
            }
        }
    }

    void final(uint8_t digest[32]) {
        uint64_t bits = len * 8;
        uint8_t pad = 0x80;
        update(&pad, 1);
        uint8_t zero = 0;
        while (buflen != 56) update(&zero, 1);
        uint8_t lenBytes[8];
        for (int i = 0; i < 8; i++) lenBytes[i] = static_cast<uint8_t>(bits >> (56 - i * 8));
        update(lenBytes, 8);
        for (int i = 0; i < 8; i++) {
            digest[i * 4 + 0] = static_cast<uint8_t>(h[i] >> 24);
            digest[i * 4 + 1] = static_cast<uint8_t>(h[i] >> 16);
            digest[i * 4 + 2] = static_cast<uint8_t>(h[i] >> 8);
            digest[i * 4 + 3] = static_cast<uint8_t>(h[i]);
        }
    }

private:
    static inline uint32_t rotr(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

    void transform(const uint8_t block[64]) {
        static const uint32_t K[64] = {
            0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
            0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
            0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
            0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
            0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
            0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
            0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
            0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
        };
        uint32_t w[64];
        for (int i = 0; i < 16; i++) {
            w[i] = ((uint32_t)block[i * 4] << 24) | ((uint32_t)block[i * 4 + 1] << 16) |
                   ((uint32_t)block[i * 4 + 2] << 8) | (uint32_t)block[i * 4 + 3];
        }
        for (int i = 16; i < 64; i++) {
            uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; i++) {
            uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            uint32_t ch = (e & f) ^ (~e & g);
            uint32_t t1 = hh + S1 + ch + K[i] + w[i];
            uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            uint32_t t2 = S0 + maj;
            hh = g; g = f; f = e; e = d + t1;
            d = c; c = b; b = a; a = t1 + t2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d;
        h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }

    uint32_t h[8];
    uint64_t len;
    size_t buflen;
    uint8_t buf[64];
};

inline void hmacSha256(const uint8_t* key, size_t keyLen,
                       const uint8_t* msg, size_t msgLen, uint8_t out[32]) {
    uint8_t k[64] = {};
    if (keyLen > 64) {
        Sha256 ctx;
        ctx.init();
        ctx.update(key, keyLen);
        ctx.final(k);
    } else {
        std::memcpy(k, key, keyLen);
    }
    uint8_t ipad[64], opad[64];
    for (int i = 0; i < 64; i++) {
        ipad[i] = k[i] ^ 0x36;
        opad[i] = k[i] ^ 0x5c;
    }
    Sha256 inner;
    inner.init();
    inner.update(ipad, 64);
    inner.update(msg, msgLen);
    uint8_t idig[32];
    inner.final(idig);
    Sha256 outer;
    outer.init();
    outer.update(opad, 64);
    outer.update(idig, 32);
    outer.final(out);
}

} // namespace audio21::protocol
