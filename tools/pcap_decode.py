#!/usr/bin/env python3
"""pcap_decode.py — разбор бинарных дампов пакетов audio21.

Читает бинарный файл (сырой дамп пакетов) и печатает для каждого пакета:
  тип, версию, флаги, длину payload, смещение.

Поддерживаемые форматы:
  - AudioPacket (мастер → сателлит, магия 0x2151, заголовок 16 байт)
  - UdpAudioHeader (смартфон → мастер, магия 0xA210/0xA211, заголовок 18 байт)

Использует ту же спецификацию wire-формата, что и protocol/codec/.
См. protocol/audio21.proto.md.

Запуск:
    python3 tools/pcap_decode.py <файл_дампа> [--max-paket N]
"""

import argparse
import struct
import sys

# Магические константы (совпадают с protocol/codec/packet.hpp)
AUDIO_MAGIC = 0x2151
UDP_MAGIC = 0xA210
UDP_MAGIC_AUTH = 0xA211

AUDIO_HEADER_SIZE = 16
UDP_HEADER_SIZE = 18

# Флаги
FLAG_EOF = 0x01
FLAG_KEYFRAME = 0x02
FLAG_DISCOVERY_REQ = 0x04
FLAG_DISCOVERY_RESP = 0x08

# Типы пакетов (по флагам)
PACKET_TYPE_NAMES = {
    0x00: "AUDIO",
    0x01: "HEARTBEAT",
    0x02: "DISCOVERY",
    0x03: "CONTROL",
}

# Каналы
CHANNEL_NAMES = {
    0x01: "LEFT",
    0x02: "RIGHT",
}

# Форматы семплов
SAMPLE_FORMAT_NAMES = {
    0x00: "int16",
    0x01: "float32",
}


def flags_to_type(flags: int) -> str:
    """Определить тип пакета по флагам."""
    if flags & FLAG_DISCOVERY_REQ:
        return "DISCOVERY_REQ"
    if flags & FLAG_DISCOVERY_RESP:
        return "DISCOVERY_RESP"
    if flags & FLAG_KEYFRAME:
        return "AUDIO_KEYFRAME"
    if flags & FLAG_EOF:
        return "AUDIO_EOF"
    return "AUDIO"


def decode_audio_packet(data: bytes, offset: int) -> dict:
    """Разобрать AudioPacket (16-байт заголовок + payload)."""
    if len(data) - offset < AUDIO_HEADER_SIZE:
        return None

    magic, version, flags, timestamp, packet_id, channel, sample_fmt, payload_len = struct.unpack_from(
        "<HBBIIBBH", data, offset
    )

    if magic != AUDIO_MAGIC:
        return None

    payload_start = offset + AUDIO_HEADER_SIZE
    payload_end = payload_start + payload_len
    if payload_end > len(data):
        payload_end = len(data)

    return {
        "offset": offset,
        "type": flags_to_type(flags),
        "version": version,
        "flags": f"0x{flags:02X}",
        "timestampMs": timestamp,
        "packetId": packet_id,
        "channel": CHANNEL_NAMES.get(channel, f"0x{channel:02X}"),
        "sampleFormat": SAMPLE_FORMAT_NAMES.get(sample_fmt, f"0x{sample_fmt:02X}"),
        "payloadLength": payload_len,
        "totalSize": AUDIO_HEADER_SIZE + payload_len,
        "nextOffset": payload_end,
    }


def decode_udp_packet(data: bytes, offset: int) -> dict:
    """Разобрать UdpAudioHeader (18-байт заголовок + payload + опциональный HMAC)."""
    if len(data) - offset < UDP_HEADER_SIZE:
        return None

    magic, version, flags, sequence, timestamp, sample_rate, channels, bits, payload_len = struct.unpack_from(
        "<HBBIIHBBH", data, offset
    )

    if magic not in (UDP_MAGIC, UDP_MAGIC_AUTH):
        return None

    authenticated = magic == UDP_MAGIC_AUTH
    hmac_size = 8 if authenticated else 0

    payload_start = offset + UDP_HEADER_SIZE
    payload_end = payload_start + payload_len
    total_end = payload_end + hmac_size

    if total_end > len(data):
        total_end = len(data)

    return {
        "offset": offset,
        "type": "AUTH_UDP" if authenticated else "UDP_AUDIO",
        "version": version,
        "flags": f"0x{flags:02X}",
        "sequence": sequence,
        "timestampSamples": timestamp,
        "sampleRate": sample_rate,
        "channels": channels,
        "bitsPerSample": bits,
        "payloadLength": payload_len,
        "hmacSize": hmac_size,
        "authenticated": authenticated,
        "totalSize": UDP_HEADER_SIZE + payload_len + hmac_size,
        "nextOffset": total_end,
    }


def decode_file(data: bytes, max_packets: int = 0) -> None:
    """Разобрать все пакеты в данных."""
    offset = 0
    count = 0

    while offset < len(data):
        # Пропустить ведущие нули (выравнивание между пакетами в дампе).
        while offset < len(data) and data[offset] == 0:
            offset += 1
        if offset >= len(data):
            break

        # Попробовать определить формат по первым двум байтам (магия).
        if offset + 1 >= len(data):
            break

        magic = struct.unpack_from("<H", data, offset)[0]

        result = None
        if magic == AUDIO_MAGIC:
            result = decode_audio_packet(data, offset)
        elif magic in (UDP_MAGIC, UDP_MAGIC_AUTH):
            result = decode_udp_packet(data, offset)

        if result is None:
            # Неизвестный формат — пропустить один байт и продолжить.
            print(f"[offset={offset:#x}] unknown format, magic=0x{magic:04X}, skipping 1 byte")
            offset += 1
            continue

        # Печать информации о пакете.
        parts = [
            f"offset={result['offset']:#06x}",
            f"type={result['type']}",
            f"ver={result['version']}",
            f"flags={result['flags']}",
            f"size={result['totalSize']}",
        ]
        if "timestampMs" in result:
            parts.append(f"tsMs={result['timestampMs']}")
            parts.append(f"id={result['packetId']}")
            parts.append(f"ch={result['channel']}")
            parts.append(f"fmt={result['sampleFormat']}")
        if "sequence" in result:
            parts.append(f"seq={result['sequence']}")
            parts.append(f"tsSamples={result['timestampSamples']}")
            parts.append(f"rate={result['sampleRate']}")
            parts.append(f"ch={result['channels']}")
            parts.append(f"bits={result['bitsPerSample']}")
            if result["authenticated"]:
                parts.append("AUTH=yes")
        parts.append(f"payloadLen={result['payloadLength']}")

        print(" | ".join(parts))

        offset = result["nextOffset"]
        count += 1
        if max_packets > 0 and count >= max_packets:
            break

    print(f"\nВсего пакетов: {count}")


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Разбор бинарных дампов пакетов audio21 (wire-формат audio21.proto.md)"
    )
    parser.add_argument("file", help="Путь к бинарному файлу дампа")
    parser.add_argument(
        "--max-packets", type=int, default=0,
        help="Максимальное число пакетов для вывода (0 = все)",
    )
    args = parser.parse_args()

    try:
        with open(args.file, "rb") as f:
            data = f.read()
    except OSError as e:
        print(f"Ошибка чтения файла: {e}", file=sys.stderr)
        return 1

    decode_file(data, args.max_packets)
    return 0


if __name__ == "__main__":
    sys.exit(main())
