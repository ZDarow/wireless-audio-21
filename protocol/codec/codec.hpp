// codec.hpp — функции кодирования/декодирования пакетов audio21.
// Header-only declarations; реализация в codec.cpp.
// Чистый C++17, без зависимостей от Arduino/ESP-IDF.
// Бинарно совместимо с core/include/wa/transport/audio_packet.hpp и
// core/include/wa/transport/udp_audio_packet.hpp.
//
// См. protocol/audio21.proto.md для спецификации wire-формата.

#pragma once

#include "packet.hpp"

#include <cstddef>
#include <cstdint>

namespace audio21::protocol {

// ---------------------------------------------------------------------------
// AudioPacket — мастер → сателлит (ESP-NOW / UDP аудио)
// ---------------------------------------------------------------------------

// Собрать аудио-пакет в буфер. Возвращает общий размер (заголовок + payload)
// или 0 при ошибке (недостаточно места / payload слишком велик).
size_t encodeAudioPacket(uint8_t* dst, size_t dstSize,
                         uint8_t channel, uint8_t sampleFormat,
                         const void* payload, uint16_t payloadLength,
                         uint32_t timestampMs, uint32_t packetId,
                         uint8_t flags = 0);

// Разобрать аудио-пакет. Возвращает true при успехе.
// payload указывает на данные внутри data; payloadSize — их длина.
bool decodeAudioPacket(const uint8_t* data, size_t size,
                       AudioPacket& hdr,
                       const uint8_t*& payload, size_t& payloadSize);

// ---------------------------------------------------------------------------
// HeartbeatPacket — сателлит → мастер (keepalive / discovery-ответ)
// ---------------------------------------------------------------------------

size_t encodeHeartbeatPacket(uint8_t* dst, size_t dstSize,
                             uint32_t timestampMs, uint32_t packetId,
                             uint8_t channel);

bool decodeHeartbeatPacket(const uint8_t* data, size_t size,
                           HeartbeatPacket& hdr);

// ---------------------------------------------------------------------------
// UdpAudioHeader — смартфон → мастер (UDP порт 5004)
// ---------------------------------------------------------------------------

// Неаутентифицированный пакет (магия 0xA210).
size_t encodeUdpPacket(uint8_t* dst, size_t dstSize,
                       uint32_t sequence, uint32_t timestampSamples,
                       uint16_t sampleRate, uint8_t channels,
                       uint8_t bitsPerSample,
                       const void* payload, uint16_t payloadLength,
                       uint8_t flags = 0);

// Аутентифицированный пакет (магия 0xA211, HMAC-SHA256 ключом key).
// key — предварительно согласованный ключ (AUDIO_UDP_AUTH_KEY).
size_t encodeUdpPacketAuthenticated(uint8_t* dst, size_t dstSize,
                                    const uint8_t* key, size_t keyLen,
                                    uint32_t sequence, uint32_t timestampSamples,
                                    uint16_t sampleRate, uint8_t channels,
                                    uint8_t bitsPerSample,
                                    const void* payload, uint16_t payloadLength,
                                    uint8_t flags = 0);

// Разбор неаутентифицированного пакета (0xA210).
// Возвращает true при успехе.
bool decodeUdpPacket(const uint8_t* data, size_t size,
                     UdpAudioHeader& hdr,
                     const uint8_t*& payload, size_t& payloadSize);

// Разбор с проверкой аутентификации (0xA210 или 0xA211).
// Возвращает UdpAuthResult.
UdpAuthResult decodeUdpPacketAuthenticated(const uint8_t* data, size_t size,
                                           const uint8_t* key, size_t keyLen,
                                           UdpAudioHeader& hdr,
                                           const uint8_t*& payload, size_t& payloadSize);

} // namespace audio21::protocol
