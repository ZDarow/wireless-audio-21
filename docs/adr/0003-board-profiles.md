# ADR 0003: Профили плат (boards/*.json)

Статус: Принято  
Дата: 27.11.2026

## Контекст

GPIO-пины, размер PSRAM, размеры буферов и другие аппаратные параметры размазаны по `config.env`, `node_config.h`, `config.example.h` и хардкодятся в исходниках. Это приводит к:
- Конфликтам пинов (B17/B2: `AUDIO_I2S_DATA_OUT=22` и `AUDIO_OLED_SCL=22`)
- Сложности добавления новой платы (нужно править несколько файлов вручную)
- Отсутствию единственного источника истины для аппаратной конфигурации

## Решение

Ввести профили плат в формате JSON в `boards/`:
- `boards/master_s3.json` — GPIO, PSRAM, буферы для мастера (ESP32-S3)
- `boards/satellite_s3_left.json` — для левого сателлита
- `boards/satellite_s3_right.json` — для правого сателлита

Добавить генератор `boards/scripts/gen_board_config.py`, который на этапе сборки генерирует `build/board_config.h` из JSON-профиля.

### Пример `boards/master_s3.json`

```json
{
  "name": "master_s3",
  "mcu": "ESP32-S3",
  "flash_mb": 8,
  "psram_mb": 0,
  "gpio": {
    "i2s_bck": 5,
    "i2s_ws": 4,
    "i2s_data_out": 6,
    "oled_scl": 17,
    "oled_sda": 21,
    "encoder_a": 19,
    "encoder_b": 18,
    "encoder_btn": 5
  },
  "buffers": {
    "jitter_target_ms": 30,
    "delay_max_ms": 200,
    "audio_batch_samples": 117
  },
  "wifi": {
    "espnow_channel": 6,
    "udp_port": 5004
  }
}
```

### Генерация

`build/board_config.h` генерируется скриптом `boards/scripts/gen_board_config.py boards/master_s3.json > build/board_config.h` и подключается через `-include build/board_config.h` или `-DBOARD_CONFIG_H`.

### Замена хардкода

Все `#define PIN_*` и `GPIO_NUM_*` в `firmware/`, `core/`, `platform/`, `apps/` заменяются на `#include "board_config.h"` с использованием констант из профиля.

## Критерий готовности

- `git grep "GPIO_NUM_4\|#define PIN_"` в `firmware/`, `core/`, `platform/`, `apps/` — пуст (нет хардкода GPIO)
- Новая плата добавляется за счёт одного JSON-файла + одной строки в build-конфиге
- `board_config.h` генерируется в CI на этапе сборки
- `docs/hardware.md` содержит таблицу профилей плат

## Альтернативы, рассмотренные

| Альтернатива | Почему отброшена |
|--------------|------------------|
| Оставить хардкод в `config.env` + `node_config.h` | Привёл к конфликту пинов B17/B2, нет единого источника |
| Препроцессорные `#ifdef BOARD_MASTER_S3` | Нарушает чистоту кода, усложняет добавление новых плат |

## Связанные файлы

- `boards/master_s3.json`, `boards/satellite_s3_left.json`, `boards/satellite_s3_right.json`
- `boards/scripts/gen_board_config.py`
- `build/board_config.h` (генерируется, не коммитится)
- `docs/hardware.md` (таблица профилей)
- `docs/adr/0003-board-profiles.md` (этот документ)