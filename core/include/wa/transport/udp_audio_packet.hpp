// udp_audio_packet.hpp — формат UDP-пакета смартфон → мастер.
// Header-only, чистый C++17, без зависимостей от Arduino.
#pragma once

#include <stdint.h>
#include <string.h>

#include "wa/transport/auth.hpp"

namespace audio21 {

struct UdpAudioHeader {
    uint16_t magic;
    uint8_t  protocolVersion;
    uint8_t  flags;
    uint32_t sequence;
    uint32_t timestampSamples;
    uint16_t sampleRate;
    uint8_t  channels;
    uint8_t  bitsPerSample;
    uint16_t payloadLength;
} __attribute__((packed));

static_assert(sizeof(UdpAudioHeader) == 18, "UdpAudioHeader must be 18 bytes");

constexpr uint16_t kUdpMagic = 0xA210;
constexpr uint16_t kUdpMagicAuthenticated = 0xA211;
constexpr uint8_t  kUdpProtocolVersion = 1;
constexpr size_t   kUdpMaxPayload = 1200;
constexpr size_t   kUdpAuthHmacSize = 8;
constexpr size_t   kUdpPacketSize = sizeof(UdpAudioHeader) + kUdpMaxPayload;

constexpr uint8_t kUdpFlagEndOfStream = 0x01;
constexpr uint8_t kUdpFlagKeyframe    = 0x02;

enum class UdpAuthResult : uint8_t {
    Unauthenticated,
    Authenticated,
    Invalid,
};

inline size_t buildUdpPacketMagic(uint8_t* dst, size_t dstSize,
                                  uint16_t magic,
                                  const uint8_t* key, size_t keyLen,
                                  uint32_t sequence, uint32_t timestampSamples,
                                  uint16_t sampleRate, uint8_t channels,
                                  uint8_t bitsPerSample,
                                  const void* payload, uint16_t payloadLength,
                                  uint8_t flags = 0) {
    if (payloadLength > kUdpMaxPayload) return 0;
    size_t hmacSize = (magic == kUdpMagicAuthenticated) ? kUdpAuthHmacSize : 0;
    if (dstSize < sizeof(UdpAudioHeader) + payloadLength + hmacSize) return 0;

    UdpAudioHeader h;
    h.magic = magic;
    h.protocolVersion = kUdpProtocolVersion;
    h.flags = flags;
    h.sequence = sequence;
    h.timestampSamples = timestampSamples;
    h.sampleRate = sampleRate;
    h.channels = channels;
    h.bitsPerSample = bitsPerSample;
    h.payloadLength = payloadLength;

    memcpy(dst, &h, sizeof(UdpAudioHeader));
    if (payload && payloadLength) memcpy(dst + sizeof(UdpAudioHeader), payload, payloadLength);

    if (hmacSize > 0 && key) {
        size_t msgLen = sizeof(UdpAudioHeader) + payloadLength;
        uint8_t hmac[32];
        hmacSha256(key, keyLen, dst, msgLen, hmac);
        memcpy(dst + sizeof(UdpAudioHeader) + payloadLength, hmac, hmacSize);
    }

    return sizeof(UdpAudioHeader) + payloadLength + hmacSize;
}

inline size_t buildUdpPacketAuthenticated(uint8_t* dst, size_t dstSize,
                                          const uint8_t* key, size_t keyLen,
                                          uint32_t sequence, uint32_t timestampSamples,
                                          uint16_t sampleRate, uint8_t channels,
                                          uint8_t bitsPerSample,
                                          const void* payload, uint16_t payloadLength,
                                          uint8_t flags = 0) {
    return buildUdpPacketMagic(dst, dstSize, kUdpMagicAuthenticated, key, keyLen,
                               sequence, timestampSamples, sampleRate, channels,
                               bitsPerSample, payload, payloadLength, flags);
}

inline UdpAuthResult parseUdpPacket(const uint8_t* data, size_t size,
                                    const uint8_t* key, size_t keyLen,
                                    UdpAudioHeader& hdr,
                                    const uint8_t*& payload, size_t& payloadSize) {
    if (size < sizeof(UdpAudioHeader)) return UdpAuthResult::Invalid;
    memcpy(&hdr, data, sizeof(UdpAudioHeader));

    if (hdr.magic != kUdpMagic && hdr.magic != kUdpMagicAuthenticated) return UdpAuthResult::Invalid;
    if (hdr.protocolVersion != kUdpProtocolVersion) return UdpAuthResult::Invalid;
    if (hdr.payloadLength > kUdpMaxPayload) return UdpAuthResult::Invalid;

    size_t expectedSize = sizeof(UdpAudioHeader) + hdr.payloadLength;
    if (hdr.magic == kUdpMagicAuthenticated) expectedSize += kUdpAuthHmacSize;
    if (size < expectedSize) return UdpAuthResult::Invalid;

    if (hdr.bitsPerSample != 16) return UdpAuthResult::Invalid;

    payload = data + sizeof(UdpAudioHeader);
    payloadSize = hdr.payloadLength;

    if (hdr.magic == kUdpMagicAuthenticated) {
        if (!key || keyLen == 0) return UdpAuthResult::Invalid;
        size_t msgLen = sizeof(UdpAudioHeader) + hdr.payloadLength;
        uint8_t hmac[32];
        hmacSha256(key, keyLen, data, msgLen, hmac);
        const uint8_t* receivedHmac = data + expectedSize - kUdpAuthHmacSize;
        for (size_t i = 0; i < kUdpAuthHmacSize; i++) {
            if (hmac[i] != receivedHmac[i]) return UdpAuthResult::Invalid;
        }
        return UdpAuthResult::Authenticated;
    }

    // Не-аутентифицированный пакет (0xA210) — допустим только в режиме разработки.
#if defined(WA_DEV_ALLOW_DEFAULTS)
    return UdpAuthResult::Unauthenticated;
#else
    return UdpAuthResult::Invalid;
#endif
}

#if defined(WA_DEV_ALLOW_DEFAULTS)
// Не-аутентифицированный пакет (магия 0xA210) — только для разработки.
// В производстве используется только buildUdpPacketAuthenticated().
inline size_t buildUdpPacket(uint8_t* dst, size_t dstSize,
                             uint32_t sequence, uint32_t timestampSamples,
                             uint16_t sampleRate, uint8_t channels,
                             uint8_t bitsPerSample,
                             const void* payload, uint16_t payloadLength,
                             uint8_t flags = 0) {
    return buildUdpPacketMagic(dst, dstSize, kUdpMagic, nullptr, 0,
                               sequence, timestampSamples, sampleRate, channels,
                               bitsPerSample, payload, payloadLength, flags);
}

// Загрузка без ключа — только для разработки. Возвращает Unauthenticated
// для 0xA210, Invalid для 0xA211 (ключ обязателен).
inline bool parseUdpPacket(const uint8_t* data, size_t size, UdpAudioHeader& hdr,
                           const uint8_t*& payload, size_t& payloadSize) {
    return parseUdpPacket(data, size, nullptr, 0, hdr, payload, payloadSize)
           == UdpAuthResult::Unauthenticated;
}
#endif // WA_DEV_ALLOW_DEFAULTS

} // namespace audio21
