// codec.cpp — реализация кодирования/декодирования пакетов audio21.
// Чистый C++17, без зависимостей от Arduino/ESP-IDF.
// Бинарно совместимо с core/include/wa/transport/audio_packet.hpp и
// core/include/wa/transport/udp_audio_packet.hpp.

#include "codec.hpp"

#include <cstring>

namespace audio21::protocol {

// ===========================================================================
// AudioPacket — мастер → сателлит
// ===========================================================================

size_t encodeAudioPacket(uint8_t* dst, size_t dstSize,
                         uint8_t channel, uint8_t sampleFormat,
                         const void* payload, uint16_t payloadLength,
                         uint32_t timestampMs, uint32_t packetId,
                         uint8_t flags) {
    if (dstSize < kAudioHeaderSize + payloadLength) return 0;
    if (payloadLength > kAudioMaxPayload) return 0;

    AudioPacket h;
    h.magic = kAudioMagic;
    h.protocolVersion = kProtocolVersion;
    h.flags = flags;
    h.timestampMs = timestampMs;
    h.packetId = packetId;
    h.channel = channel;
    h.sampleFormat = sampleFormat;
    h.payloadLength = payloadLength;

    std::memcpy(dst, &h, kAudioHeaderSize);
    if (payload && payloadLength) {
        std::memcpy(dst + kAudioHeaderSize, payload, payloadLength);
    }
    return kAudioHeaderSize + payloadLength;
}

bool decodeAudioPacket(const uint8_t* data, size_t size,
                       AudioPacket& hdr,
                       const uint8_t*& payload, size_t& payloadSize) {
    if (size < kAudioHeaderSize) return false;
    std::memcpy(&hdr, data, kAudioHeaderSize);
    if (hdr.magic != kAudioMagic) return false;
    if (hdr.protocolVersion != kProtocolVersion) return false;
    if (kAudioHeaderSize + hdr.payloadLength > size) return false;

    payload = data + kAudioHeaderSize;
    payloadSize = hdr.payloadLength;
    return true;
}

// ===========================================================================
// HeartbeatPacket — сателлит → мастер
// ===========================================================================

size_t encodeHeartbeatPacket(uint8_t* dst, size_t dstSize,
                             uint32_t timestampMs, uint32_t packetId,
                             uint8_t channel) {
    if (dstSize < kAudioHeaderSize) return 0;

    HeartbeatPacket h;
    h.magic = kAudioMagic;
    h.protocolVersion = kProtocolVersion;
    h.flags = kFlagDiscoveryResp;
    h.timestampMs = timestampMs;
    h.packetId = packetId;
    h.channel = channel;
    h.sampleFormat = kSampleFormatInt16;
    h.payloadLength = 0;

    std::memcpy(dst, &h, kAudioHeaderSize);
    return kAudioHeaderSize;
}

bool decodeHeartbeatPacket(const uint8_t* data, size_t size,
                           HeartbeatPacket& hdr) {
    if (size < kAudioHeaderSize) return false;
    std::memcpy(&hdr, data, kAudioHeaderSize);
    if (hdr.magic != kAudioMagic) return false;
    if (hdr.protocolVersion != kProtocolVersion) return false;
    if ((hdr.flags & kFlagDiscoveryResp) == 0) return false;
    if (hdr.payloadLength != 0) return false;
    return true;
}

// ===========================================================================
// UdpAudioHeader — смартфон → мастер
// ===========================================================================

size_t encodeUdpPacket(uint8_t* dst, size_t dstSize,
                       uint32_t sequence, uint32_t timestampSamples,
                       uint16_t sampleRate, uint8_t channels,
                       uint8_t bitsPerSample,
                       const void* payload, uint16_t payloadLength,
                       uint8_t flags) {
    return encodeUdpPacketAuthenticated(dst, dstSize, nullptr, 0,
                                        sequence, timestampSamples,
                                        sampleRate, channels, bitsPerSample,
                                        payload, payloadLength, flags);
}

size_t encodeUdpPacketAuthenticated(uint8_t* dst, size_t dstSize,
                                    const uint8_t* key, size_t keyLen,
                                    uint32_t sequence, uint32_t timestampSamples,
                                    uint16_t sampleRate, uint8_t channels,
                                    uint8_t bitsPerSample,
                                    const void* payload, uint16_t payloadLength,
                                    uint8_t flags) {
    if (payloadLength > kUdpMaxPayload) return 0;

    uint16_t magic = (key && keyLen > 0) ? kUdpMagicAuthenticated : kUdpMagic;
    size_t hmacSize = (magic == kUdpMagicAuthenticated) ? kUdpAuthHmacSize : 0;
    if (dstSize < kUdpHeaderSize + payloadLength + hmacSize) return 0;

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

    std::memcpy(dst, &h, kUdpHeaderSize);
    if (payload && payloadLength) {
        std::memcpy(dst + kUdpHeaderSize, payload, payloadLength);
    }

    if (hmacSize > 0 && key) {
        size_t msgLen = kUdpHeaderSize + payloadLength;
        uint8_t hmac[32];
        hmacSha256(key, keyLen, dst, msgLen, hmac);
        std::memcpy(dst + kUdpHeaderSize + payloadLength, hmac, hmacSize);
    }

    return kUdpHeaderSize + payloadLength + hmacSize;
}

bool decodeUdpPacket(const uint8_t* data, size_t size,
                     UdpAudioHeader& hdr,
                     const uint8_t*& payload, size_t& payloadSize) {
    auto result = decodeUdpPacketAuthenticated(data, size, nullptr, 0, hdr, payload, payloadSize);
    return result == UdpAuthResult::Unauthenticated;
}

UdpAuthResult decodeUdpPacketAuthenticated(const uint8_t* data, size_t size,
                                           const uint8_t* key, size_t keyLen,
                                           UdpAudioHeader& hdr,
                                           const uint8_t*& payload, size_t& payloadSize) {
    if (size < kUdpHeaderSize) return UdpAuthResult::Invalid;
    std::memcpy(&hdr, data, kUdpHeaderSize);

    if (hdr.magic != kUdpMagic && hdr.magic != kUdpMagicAuthenticated) return UdpAuthResult::Invalid;
    if (hdr.protocolVersion != kUdpProtocolVersion) return UdpAuthResult::Invalid;
    if (hdr.payloadLength > kUdpMaxPayload) return UdpAuthResult::Invalid;

    size_t expectedSize = kUdpHeaderSize + hdr.payloadLength;
    if (hdr.magic == kUdpMagicAuthenticated) expectedSize += kUdpAuthHmacSize;
    if (size < expectedSize) return UdpAuthResult::Invalid;

    // Аудио-поток: только 16-битный PCM.
    if (hdr.bitsPerSample != 16) return UdpAuthResult::Invalid;

    payload = data + kUdpHeaderSize;
    payloadSize = hdr.payloadLength;

    if (hdr.magic == kUdpMagicAuthenticated) {
        if (!key || keyLen == 0) return UdpAuthResult::Invalid;
        size_t msgLen = kUdpHeaderSize + hdr.payloadLength;
        uint8_t hmac[32];
        hmacSha256(key, keyLen, data, msgLen, hmac);
        const uint8_t* receivedHmac = data + expectedSize - kUdpAuthHmacSize;
        for (size_t i = 0; i < kUdpAuthHmacSize; i++) {
            if (hmac[i] != receivedHmac[i]) return UdpAuthResult::Invalid;
        }
        return UdpAuthResult::Authenticated;
    }

    return UdpAuthResult::Unauthenticated;
}

} // namespace audio21::protocol
