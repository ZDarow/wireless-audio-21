#!/usr/bin/env python3
"""
gen_board_config.py — генератор board_config.h из JSON-профиля платы.

Читает boards/<имя>.json и генерирует build/board_config.h с #define
макросами для всех GPIO, буферов, Wi-Fi, аудио и ролей.

Использование:
    python3 boards/scripts/gen_board_config.py boards/master_s3.json [build/board_config.h]

Если выходной файл не указан, результат пишется в stdout.
"""

import json
import sys
from pathlib import Path


def json_value_to_cpp(value):
    """Конвертирует значение JSON в C++ литерал."""
    if value is None:
        return "-1"  # неиспользуемый пин / не задан
    if isinstance(value, bool):
        return "true" if value else "false"
    if isinstance(value, (int, float)):
        return str(value)
    if isinstance(value, str):
        return f'"{value}"'
    raise ValueError(f"Неподдерживаемый тип JSON: {type(value)}")


def generate_header(profile: dict) -> str:
    """Генерирует содержимое board_config.h из профиля платы."""
    name = profile["name"].upper()
    mcu = profile["mcu"]

    lines = []
    lines.append("//")
    lines.append(f"// board_config.h — сгенерировано из профиля '{profile['name']}'")
    lines.append("// Инструмент: boards/scripts/gen_board_config.py")
    lines.append("// НЕ РЕДАКТИРОВАТЬ ВРУЧНУЮ — править boards/<имя>.json")
    lines.append("//")
    lines.append("")
    lines.append("#ifndef BOARD_CONFIG_H")
    lines.append("#define BOARD_CONFIG_H")
    lines.append("")
    lines.append(f"#define BOARD_NAME \"{profile['name']}\"")
    lines.append(f"#define BOARD_MCU \"{mcu}\"")
    lines.append(f"#define BOARD_FLASH_MB {profile['flash_mb']}")
    lines.append(f"#define BOARD_PSRAM_MB {profile['psram_mb']}")
    lines.append(f"#define BOARD_PARTITION \"{profile.get('partition', 'default.csv')}\"")
    lines.append(f"#define BOARD_MEMORY_TYPE \"{profile.get('memory_type', 'qio')}\"")
    lines.append("")

    # GPIO
    lines.append("// ============================================================")
    lines.append("// GPIO — пины платформы")
    lines.append("// ============================================================")
    gpio = profile.get("gpio", {})
    for key, value in gpio.items():
        macro = f"BOARD_GPIO_{key.upper()}"
        lines.append(f"#define {macro} {json_value_to_cpp(value)}")
    lines.append("")

    # Buffers
    lines.append("// ============================================================")
    lines.append("// Буферы и размеры")
    lines.append("// ============================================================")
    buffers = profile.get("buffers", {})
    for key, value in buffers.items():
        macro = f"BOARD_BUFFER_{key.upper()}"
        lines.append(f"#define {macro} {json_value_to_cpp(value)}")
    lines.append("")

    # Wi-Fi
    lines.append("// ============================================================")
    lines.append("// Wi-Fi / ESP-NOW")
    lines.append("// ============================================================")
    wifi = profile.get("wifi", {})
    for key, value in wifi.items():
        macro = f"BOARD_WIFI_{key.upper()}"
        lines.append(f"#define {macro} {json_value_to_cpp(value)}")
    lines.append("")

    # Audio
    lines.append("// ============================================================")
    lines.append("// Аудио")
    lines.append("// ============================================================")
    audio = profile.get("audio", {})
    for key, value in audio.items():
        macro = f"BOARD_AUDIO_{key.upper()}"
        lines.append(f"#define {macro} {json_value_to_cpp(value)}")
    lines.append("")

    # Roles
    lines.append("// ============================================================")
    lines.append("// Роли узла")
    lines.append("// ============================================================")
    roles = profile.get("roles", {})
    for key, value in roles.items():
        macro = f"BOARD_ROLE_{key.upper()}"
        lines.append(f"#define {macro} {json_value_to_cpp(value)}")
    lines.append("")

    lines.append("#endif // BOARD_CONFIG_H")
    lines.append("")

    return "\n".join(lines)


def main():
    if len(sys.argv) < 2:
        print("Использование: gen_board_config.py <board.json> [output.h]")
        print("Пример:  gen_board_config.py boards/master_s3.json build/board_config.h")
        sys.exit(1)

    board_path = Path(sys.argv[1])
    if not board_path.exists():
        print(f"Ошибка: файл не найден: {board_path}", file=sys.stderr)
        sys.exit(1)

    with board_path.open("r", encoding="utf-8") as f:
        profile = json.load(f)

    header = generate_header(profile)

    if len(sys.argv) >= 3:
        output_path = Path(sys.argv[2])
        output_path.parent.mkdir(parents=True, exist_ok=True)
        with output_path.open("w", encoding="utf-8") as f:
            f.write(header)
        print(f"Сгенерировано: {output_path}")
    else:
        print(header, end="")


if __name__ == "__main__":
    main()
