# audio21 — спецификация протокола (краткая ссылка)

Полная спецификация wire-формата протокола находится в:
- [`protocol/audio21.proto.md`](protocol/audio21.proto.md) — форматы пакетов, магические числа, HMAC, анти-replay, heartbeat, ESP-NOW ограничения, обратная совместимость

## Содержимое спецификации

| Раздел | Описание |
|--------|----------|
| §1 | Магические константы (`AUDIO_MAGIC=0x2151`, `UDP_MAGIC=0xA210`, `UDP_MAGIC_AUTH=0xA211`) |
| §2 | Типы пакетов (AUDIO, HEARTBEAT, DISCOVERY, CONTROL) и флаги |
| §3 | Формат аудио-пакета мастер→сателлит (16-байт заголовок, каналы, форматы семплов) |
| §4 | Формат UDP-пакета смартфон→мастер (18-байт заголовок, HMAC-SHA256 для 0xA211) |
| §5 | Анти-replay (kэш packetId, N=4 на пира) |
| §6 | Heartbeat (сателлит шлёт discovery-response каждые 2000 мс) |
| §7 | ESP-NOW ограничения (LMK шифрование unicast, broadcast без шифрования) |
| §8 | Обратная совместимость (master принимает 0xA210 и 0xA211) |

## Связь с кодом

- Формат пакетов реализован в `protocol/codec/packet.hpp` и `protocol/codec/codec.{hpp,cpp}`
- Структуры C++ в `core/include/wa/transport/audio_packet.hpp` и `core/include/wa/transport/udp_audio_packet.hpp`
- Host-тесты формата пакетов: `test/unit/codec/codec_test.cpp` (9 тестов)
- Инструмент декодирования pcap: `tools/pcap_decode.py`

---
*Это краткий справочник. Авторитетный источник — `protocol/audio21.proto.md`.*