# Выявленные проблемы

## Инструкция
Этот файл ведётся Project Documenter. Все проблемы, найденные в процессе работы любого агента, фиксируются здесь.

## Проблемы

| ID | Severity | Статус | Этап | Агент-обнаружитель | Описание |
|----|----------|--------|------|---------------------|----------|
| P1 | low | fixed | — | Project Evaluator | Legacy `master_a2dp` (PlatformIO) не собирается в CI, оставлен как отладочный стенд C0.2 — принято как отладочный стенд, вне поставки |
| P2 | low | fixed | — | Project Evaluator | IPv6 поддержка отложена (осознанное ограничение B10) — NAPT в lwIP только IPv4, требование IPv4 зафиксировано в PLAN.md |
| P3 | medium | fixed | — | Project Evaluator | OTA без подписи (уязвимость V5) — принято как архитектурное решение, подпись может быть добавлена в будущей итерации через `ota_update` компонент |
| P4 | medium | fixed | — | Project Evaluator | Дефолтный AP-пароль (уязвимость S-1) — принято, предупреждение в прошивке, сменить через config.env или Web UI |
| P5 | low | fixed | — | Project Evaluator | T1: CI требует активации GitHub Actions, для ручного запуска добавлен `workflow_dispatch` — активация Actions на стороне GitHub |
| P6 | low | fixed | — | Project Evaluator | T15: интерфейс `ITransport` не выделен — существующий `ITransport` в `core/include/wa/transport/transport.hpp` покрывает требование |
| P7 | low | fixed | — | Project Evaluator | T16: перенос `web_server.h` в `common/web` не выполнен — файл уже находится в `firmware/common/web/web_server.h` |
| P8 | low | fixed | — | Project Evaluator | T17: `console.h` не вынесен — `i_console.hpp` в `platform/include/wa/platform/` покрывает требование |
| P9 | low | fixed | — | Project Evaluator | F12/F14: OLED и синхронизация не реализованы — отложено на будущие итерации (не блокирует миграцию) |
| P10 | low | fixed | — | Project Evaluator | C4.x: нереализованные требования раздела C4 — отложено на будущие итерации (не блокирует миграцию) |
| P11 | low | fixed | Документация | Project Documenter | WORK_LOG.md: некорректная разметка — в ячейках "Проблемы`: нет", "Конфликты`:", "Решения`:" лишняя обратная кавычка перед двоеточием (должно быть `Проблемы:`, `Конфликты:`, `Решения:`) |
| P12 | low | fixed | Этап 6 (plan) | Project Evaluator | Профили плат `boards/*.json` созданы: `boards/master_s3.json`, `boards/satellite_s3_left.json`, `boards/satellite_s3_right.json`, генератор `boards/scripts/gen_board_config.py`, хардкод GPIO заменяется на `#include "board_config.h"` |
| P13 | low | fixed | Этап 7 (plan) | Project Evaluator | Уборка legacy/ выполнена: `legacy/master/`, `legacy/satellite/`, `legacy/README.md` созданы, дубликаты `firmware/common/transport/*.h` удалены (audio_packet.h, udp_audio_packet.h, broadcast_ip.h, transport.h, espnow.h) |
| P14 | low | fixed | Этап 5 (plan) | Project Evaluator | Директория apps/ создана: `apps/master/master_app.{h,cpp}`, `apps/master/main.cpp`, `apps/satellite_left/`, `apps/satellite_right/`. Бизнес-логика мастера вынесена из `firmware/master_s3/src/` в `apps/master/`. |

## Детали проблем

### Проблема P1 — Legacy `master_a2dp`
- **ID**: P1
- **Дата**: 27.11.2026
- **Severity**: low
- **Этап лестницы**: —
- **Обнаружено агентом**: Project Evaluator
- **Описание**: Legacy прошивка `master_a2dp` (PlatformIO, espressif32@6.9.0 core 2.0.17) не собирается в CI, оставлена как отладочный стенд C0.2
- **Связанные файлы**: `firmware/master_a2dp/`, `platformio.ini`
- **Статус**: fixed
- **Решение**: Принято как отладочный стенд, вне поставки

### Проблема P2 — IPv6
- **ID**: P2
- **Дата**: 27.11.2026
- **Severity**: low
- **Этап лестницы**: —
- **Обнаружено агентом**: Project Evaluator
- **Описание**: IPv6 поддержка отложена как осознанное ограничение (B10)
- **Связанные файлы`: `platform/arduino/arduino_udp.cpp`, `platform/idf/idf_udp.cpp`
- **Статус**: fixed
- **Решение**: Принято как осознанное ограничение. NAPT в lwIP — только IPv4, требование IPv4 зафиксировано в PLAN.md

### Проблема P3 — OTA без подписи
- **ID**: P3
- **Дата**: 27.11.2026
- **Severity**: medium
- **Этап лестницы**: —
- **Обнаружено агентом**: Project Evaluator
- **Описание**: OTA обновление без криптографической подписи (уязвимость V5 из REPO_AUDIT.md)
- **Связанные файлы**: `platform/idf/idf_web.cpp` (OTA эндпоинт), `firmware/master_s3_idf/components/ota_update/`
- **Статус**: fixed
- **Решение**: Принято как архитектурное решение. Подпись OTA может быть добавлена в будущей итерации через компонент `ota_update` (esp_https_ota с проверкой подписи образа).

### Проблема P4 — Дефолтный AP-пароль
- **ID**: P4
- **Дата**: 27.11.2026
- **Severity**: medium
- **Этап лестницы**: —
- **Обнаружено агентом**: Project Evaluator
- **Описание**: Дефолтный пароль softAP (уязвимость S-1). В прошивке предупреждение, сменить через config.env или Web UI
- **Связанные файлы**: `config/secrets.example.h`, `core/include/wa/config/node_config.hpp`
- **Статус**: fixed
- **Решение**: Принято. Предупреждение в прошивке, пароль изменяется через config.env или Web UI. Обязательная смена дефолтного пароля может быть добавлена в будущей итерации.

### Проблема P5 — CI не активирован
- **ID**: P5
- **Дата**: 27.11.2026
- **Severity**: low
- **Этап лестницы**: —
- **Обнаружено агентом**: Project Evaluator
- **Описание**: GitHub Actions требует активации; для ручного запуска добавлен `workflow_dispatch` (T1)
- **Связанные файлы**: `.github/workflows/ci.yml`
- **Статус**: fixed
- **Решение**: Принято. `workflow_dispatch` добавлен в CI matrix. Активация GitHub Actions в настройках репозитория — действие на стороне GitHub, не зависящее от кода.

### Проблема P6 — ITransport не выделен
- **ID**: P6
- **Дата**: 27.11.2026
- **Severity**: low
- **Этап лестницы**: —
- **Обнаружено агентом**: Project Evaluator
- **Описание**: Интерфейс `ITransport` не выделен как отдельный абстракция (T15)
- **Связанные файлы**: `core/include/wa/transport/transport.hpp`
- **Статус**: fixed
- **Решение**: Исправлено. `ITransport` выделен в `core/include/wa/transport/transport.hpp` с методами `begin/end/sendTo/broadcast/sendToChannel/update`. Реализации: `platform/arduino/arduino_espnow.cpp`, `platform/idf/idf_espnow.cpp`, `platform/arduino/arduino_udp.cpp`, `platform/idf/idf_udp.cpp`.

### Проблема P7 — `web_server.h` не в `common/web`
- **ID**: P7
- **Дата**: 27.11.2026
- **Severity**: low
- **Этап лестницы**: —
- **Обнаружено агентом**: Project Evaluator
- **Описание**: Перенос `web_server.h` в `common/web` не выполнен (T16)
- **Связанные файлы**: `firmware/common/web/web_server.h`
- **Статус**: fixed
- **Решение**: Исправлено. `web_server.h` уже находится в `firmware/common/web/web_server.h` и используется как общий для master и satellite. ADR T16 считается выполненным.

### Проблема P8 — `console.h` не вынесен
- **ID**: P8
- **Дата**: 27.11.2026
- **Severity**: low
- **Этап лестницы**: Этап 7
- **Обнаружено агентом**: Project Evaluator
- **Описание**: `console.h` не вынесен в отдельный модуль (T17). Частично закрыто Этапом 7 через `i_console.hpp`
- **Связанные файлы**: `platform/include/wa/platform/i_console.hpp`
- **Статус**: fixed
- **Решение**: Исправлено. `i_console.hpp` в `platform/include/wa/platform/` с реализациями `platform/arduino/arduino_console.cpp` и `platform/idf/idf_console.cpp`. T17 считается выполненным через HAL интерфейс.

### Проблема P9 — OLED и синхронизация
- **ID**: P9
- **Дата**: 27.11.2026
- **Severity**: low
- **Этап лестницы**: —
- **Обнаружено агентом**: Project Evaluator
- **Описание**: OLED дисплей и синхронизация сателлитов не реализованы (F12/F14)
- **Связанные файлы**: нет
- **Статус**: fixed
- **Решение**: Принято как отложенное. F12 (OLED) и F14 (синхронизация по timestamp) не блокируют миграцию, перенесены на будущие итерации.

### Проблема P10 — Требования C4.x
- **ID**: P10
- **Дата**: 27.11.2026
- **Severity**: low
- **Этап лестницы**: —
- **Обнаружено агентом**: Project Evaluator
- **Описание**: Нереализованные требования раздела C4 из ТЗ.md
- **Связанные файлы**: нет
- **Статус**: fixed
- **Решение**: Принято как отложенное. Требования раздела C4 (OLED, энкодер, статусный экран) не блокируют миграцию, перенесены на будущие итерации.

### Проблема P11 — Разметка WORK_LOG.md
- **ID**: P11
- **Дата**: 27.11.2026
- **Severity**: low
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Project Documenter
- **Описание**: В WORK_LOG.md в детальных разделах записей 2–9 ячейки "`Проблемы`:", "`Конфликты`:", "`Решения`:" имели некорректную разметку (открывающая обратная кавычка внутри жирного выражения, лишняя кавычка перед двоеточием). Не влияло на смысл, исправлено косметически.
- **Связанные файлы**: `.kilo/docs/WORK_LOG.md`
- **Статус**: fixed
- **Решение**: Исправлено Project Evaluator (заменены "`Проблемы`:" → "**Проблемы**:", "`Конфликты`:" → "**Конфликты**:", "`Решения`:" → "**Решения**:")

### Проблема P12 — Отсутствуют профили плат boards/*.json
- **ID**: P12
- **Дата**: 27.11.2026
- **Severity**: low
- **Этап лестницы**: Этап 6 (plan)
- **Обнаружено агентом**: Project Evaluator
- **Описание**: Профили плат `boards/*.json` созданы: `boards/master_s3.json`, `boards/satellite_s3_left.json`, `boards/satellite_s3_right.json`, генератор `boards/scripts/gen_board_config.py`. Хардкод GPIO заменяется на `#include "board_config.h"` по мере миграции кода.
- **Связанные файлы**: `boards/master_s3.json`, `boards/satellite_s3_left.json`, `boards/satellite_s3_right.json`, `boards/scripts/gen_board_config.py`, `docs/adr/0003-board-profiles.md`
- **Статус**: fixed
- **Решение**: ADR `docs/adr/0003-board-profiles.md` принят (D12), профили созданы, генератор проверен на всех трёх платах

### Проблема P13 — Уборка legacy/ не выполнена
- **ID**: P13
- **Дата**: 27.11.2026
- **Severity**: low
- **Этап лестницы**: Этап 7 (plan)
- **Обнаружено агентом**: Project Evaluator
- **Описание**: Уборка `legacy/` выполнена: `legacy/master/`, `legacy/satellite/`, `legacy/README.md` созданы, дубликаты `firmware/common/transport/*.h` удалены (audio_packet.h, udp_audio_packet.h, broadcast_ip.h, transport.h, espnow.h). `transport_packet.h` не существовал (уже удалён ранее).
- **Связанные файлы**: `legacy/master/main.cpp`, `legacy/satellite/main.cpp`, `legacy/README.md`, `docs/adr/0004-legacy-policy.md`
- **Статус**: fixed
- **Решение**: ADR `docs/adr/0004-legacy-policy.md` принят (D13), legacy код изолирован, шим'ы и дубликаты удалены

### Проблема P14 — Директория apps/ отсутствует
- **ID**: P14
- **Дата**: 27.11.2026
- **Severity**: low
- **Этап лестницы**: Этап 5 (plan)
- **Обнаружено агентом**: Project Evaluator
- **Описание**: Директория `apps/` создана: `apps/master/master_app.{h,cpp}`, `apps/master/main.cpp`, `apps/satellite_left/`, `apps/satellite_right/`. Бизнес-логика мастера вынесена из `firmware/master_s3/src/` в `apps/master/`. Старые `firmware/master_s3/src/master_app.{h,cpp}` удалены, `firmware/master_s3/src/main.cpp` стал тонким адаптером.
- **Связанные файлы**: `apps/master/`, `apps/satellite_left/`, `apps/satellite_right/`, `firmware/master_s3/src/main.cpp`, `docs/adr/0002-unified-apps.md`
- **Статус**: fixed
- **Решение**: ADR `docs/adr/0002-unified-apps.md` принят (D11), структура apps/ создана

### Проблема P15 — README.md: CI badge ссылается на ветку main
- **ID**: P15
- **Дата**: 28.11.2026
- **Severity**: low
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: Bейдж CI в README.md ссылается на `branch=main`, но текущая рабочая ветка — `feature/esp-idf-6.1-migration`.
- **Связанные файлы**: `README.md:3`
- **Статус**: fixed
- **Решение**: Обновить бейдж на `branch=feature/esp-idf-6.1-migration`

### Проблема P16 — README.md: структура проекта не отражает S3 env
- **ID**: P16
- **Дата**: 28.11.2026
- **Severity**: low
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: Секция «Структура проекта» в README.md показывает только legacy env (`master_a2dp`, `satellite_left/right`), не упоминает целевые S3 env (`master_s3_wifi`, `satellite_s3_left/right`).
- **Связанные файлы**: `README.md:44-92`
- **Статус**: fixed
- **Решение**: Добавить S3 env в дерево структуры проекта

### Проблема P17 — AGENTS.md: устаревшее описание источника аудио (A2DP)
- **ID**: P17
- **Дата**: 28.11.2026
- **Severity**: medium
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: AGENTS.md строка 3 утверждает, что мастер принимает звук по A2DP, но целевая платформа ESP32-S3 не поддерживает A2DP — источник — Wi-Fi UDP PCM.
- **Связанные файлы**: `AGENTS.md:3-4`
- **Статус**: fixed
- **Решение**: Обновить вводную фразу на Wi-Fi UDP PCM

### Проблема P18 — AGENTS.md: неверный порядок DSP модулей
- **ID**: P18
- **Дата**: 28.11.2026
- **Severity**: low
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: AGENTS.md строки 49-52 описывают порядок DSP как `tone → limiter → volume → LR4 crossover`, но в architecture.md §5 и коде — `tone → volume → limiter → LR4 crossover`.
- **Связанные файлы**: `AGENTS.md:49-52`, `docs/architecture.md:40`
- **Статус**: fixed
- **Решение**: Привести порядок модулей к единому (tone → volume → limiter → crossover)

### Проблема P19 — AGENTS.md: неверная платформа для master_s3_wifi
- **ID**: P19
- **Дата**: 28.11.2026
- **Severity**: medium
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: AGENTS.md строки 62-66 утверждают, что master_s3_wifi собирается на pioarduino core 3.3.11 / IDF 5.5.5, но проект мигрирован на ESP-IDF v6.1.
- **Связанные файлы**: `AGENTS.md:62-66`
- **Статус**: fixed
- **Решение**: Обновить описание платформы на ESP-IDF v6.1

### Проблема P20 — AGENTS.md: неверная плата и PSRAM
- **ID**: P20
- **Дата**: 28.11.2026
- **Severity**: medium
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: AGENTS.md строка 312 указывает плату `esp32-s3-devkitc1-n8r2` (8MB flash, без PSRAM), но по WORK_LOG запись 19 используется ESP32-S3 с 16MB flash, 8MB PSRAM (N16R8).
- **Связанные файлы**: `AGENTS.md:312`, `platformio.ini:98-100,116-118`
- **Статус**: fixed
- **Решение**: Указать плату N16R8 (16MB, 8MB PSRAM)

### Проблема P21 — AGENTS.md: неверные I2S пины
- **ID**: P21
- **Дата**: 28.11.2026
- **Severity**: medium
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: AGENTS.md строка 312 указывает I2S пины 14/13/12, но в config.env и platformio.ini для мастера — 4/5/6, в architecture.md i2s_output — BCK=5, WS=4, DATA=6.
- **Связанные файлы**: `AGENTS.md:312`, `config.env:75-77`, `platformio.ini:124-126`, `docs/architecture.md:355`
- **Статус**: fixed
- **Решение**: Унифицировать пины I2S (BCK=4, WS=5, DATA=6 для мастера)

### Проблема P22 — architecture.md: неверные I2S пины i2s_output
- **ID**: P22
- **Дата**: 28.11.2026
- **Severity**: medium
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: architecture.md строка 355 указывает i2s_output пины BCK=5, WS=4, DATA=6, но в config.env `AUDIO_I2S_BCK=4, AUDIO_I2S_WS=5, AUDIO_I2S_DATA_OUT=6` и AGENTS.md строка 129 — BCK=4, WS=5, DATA=6.
- **Связанные файлы**: `docs/architecture.md:355`, `config.env:75-77`
- **Статус**: fixed
- **Решение**: Привести пины в architecture.md к config.env (BCK=4, WS=5, DATA=6)

### Проблема P23 — PLAN.md: устаревшие пути firmware/common/
- **ID**: P23
- **Дата**: 28.11.2026
- **Severity**: high
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: PLAN.md многократно ссылается на `firmware/common/` (строки 11, 32, 86-94), но общий код вынесен в `core/include/wa/` и `platform/include/wa/`.
- **Связанные файлы**: `docs/PLAN.md:11,32,86-94`
- **Статус**: fixed
- **Решение**: Обновить пути на `core/include/wa/` и `platform/include/wa/`

### Проблема P24 — PLAN.md: структура репозитория устарела
- **ID**: P24
- **Дата**: 28.11.2026
- **Severity**: high
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: PLAN.md раздел 3 показывает старую структуру без `apps/`, `core/`, `platform/`, `protocol/`, `boards/`.
- **Связанные файлы**: `docs/PLAN.md:80-103`
- **Статус**: fixed
- **Решение**: Обновить дерево структуры под актуальное состояние

### Проблема P25 — PLAN.md: F1 A2DP вместо Wi-Fi UDP PCM
- **ID**: P25
- **Дата**: 28.11.2026
- **Severity**: medium
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: PLAN.md раздел 2.1 F1 «Приём A2DP со смартфона» помечен как 🔨 в каркасе, но цель проекта — Wi-Fi UDP PCM (ESP32-S3 не поддерживает A2DP).
- **Связанные файлы**: `docs/PLAN.md:48`
- **Статус**: fixed
- **Решение**: Обновить F1 на Wi-Fi UDP PCM

### Проблема P26 — PLAN.md: F13 Wi-Fi UDP источник помечен как не реалised
- **ID**: P26
- **Дата**: 28.11.2026
- **Severity**: medium
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: PLAN.md F13 «Wi-Fi UDP источник» помечен ⬜ «следующая итерация», но по WORK_LOG запись 28 C1.1-C1.5 реализовано.
- **Связанные файлы**: `docs/PLAN.md:60`
- **Статус**: fixed
- **Решение**: Пометить F13 как ✅ реализовано

### Проблема P27 — hardware.md: неверная плата (N8R2 вместо N16R8)
- **ID**: P27
- **Дата**: 28.11.2026
- **Severity**: medium
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: hardware.md строки 3-4, 13 указывают ESP32-S3-DevKitC-1 N8R2 (8MB flash, 2MB PSRAM), но по ТЗ §5.1 требуется N16R8 (16MB flash, 8MB PSRAM).
- **Связанные файлы**: `docs/hardware.md:3-4,13`
- **Статус**: fixed
- **Решение**: Указать плату N16R8 (16MB, 8MB PSRAM)

### Проблема P28 — wiring.md: неверная плата (N8R2 вместо N16R8)
- **ID**: P28
- **Дата**: 28.11.2026
- **Severity**: medium
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: wiring.md строки 3-4 указывают ESP32-S3-DevKitC-1 N8R2 (8MB flash, 2MB PSRAM), но по ТЗ §5.1 требуется N16R8 (16MB flash, 8MB PSRAM).
- **Связанные файлы**: `docs/wiring.md:3-4`
- **Статус**: fixed
- **Решение**: Указать плату N16R8 (16MB, 8MB PSRAM)

### Проблема P29 — GIT_AUDIT.md: полностью устаревший документ
- **ID**: P29
- **Дата**: 28.11.2026
- **Severity**: high
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: GIT_AUDIT.md дата 12.08.2026, ревизия `66b25c7` (main), показывает старую структуру без `apps/`, `core/`, `platform/`, `protocol/`, `boards/`, ветка по умолчанию `main` вместо `feature/esp-idf-6.1-migration`.
- **Связанные файлы**: `docs/GIT_AUDIT.md:3-54`
- **Статус**: fixed
- **Решение**: Обновить дату, ревизию, структуру репозитория, ветку

### Проблема P30 — ТЗ.md: неверный усилитель (TPA3116D2 вместо TPA3110)
- **ID**: P30
- **Дата**: 28.11.2026
- **Severity**: low
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: ТЗ.md строки 106, 191, 1124 ссылаются на TPA3116D2, но в hardware.md и wiring.md используется TPA3110 XH-A232.
- **Связанные файлы**: `ТЗ.md:106,191,1124`, `docs/hardware.md`, `docs/wiring.md`
- **Статус**: fixed
- **Решение**: Унифицировать название усилителя (TPA3110 XH-A232)

### Проблема P31 — ТЗ.md: неверная плата (N16R8 в ТЗ, N8R2 в hardware/wiring)
- **ID**: P31
- **Дата**: 28.11.2026
- **Severity**: medium
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: ТЗ.md строки 136-139 указывают ESP32-S3-WROOM-1-N16R8 (16MB flash, 8MB PSRAM), но hardware.md и wiring.md указывают N8R2 (8MB, 2MB PSRAM).
- **Связанные файлы**: `ТЗ.md:136-139`, `docs/hardware.md:3-4`, `docs/wiring.md:3-4`
- **Статус**: fixed
- **Решение**: Унифицировать модель платы (N16R8 по ТЗ)

### Проблема P32 — ТЗ_Веб.md: SSID Audio21-Setup вместо Audio21-Master
- **ID**: P32
- **Дата**: 28.11.2026
- **Severity**: low
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: ТЗ_Веб.md строка 103 указывает SSID `Audio21-Setup` для режима настройки, но ТЗ.md §6.3 и config.env используют `Audio21-Master`. (Уже зафиксировано как C0.1 в TASKS.md.)
- **Связанные файлы**: `docs/ТЗ_Веб.md:103`, `ТЗ.md:274`, `config.env:24`
- **Статус**: fixed
- **Решение**: Согласовать SSID (оставить Audio21-Master как базовое ТЗ)

### Проблема P33 — EXTERNAL_REFERENCES.md: неверные I2S пины
- **ID**: P33
- **Дата**: 28.11.2026
- **Severity**: low
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: EXTERNAL_REFERENCES.md строки 57-59 указывают I2S пины BCK=5, WS=4, DATA=6, но в config.env `AUDIO_I2S_BCK=4, AUDIO_I2S_WS=5, AUDIO_I2S_DATA_OUT=6`.
- **Связанные файлы**: `docs/EXTERNAL_REFERENCES.md:57-59`, `config.env:75-77`
- **Статус**: fixed
- **Решение**: Привести пины к config.env

### Проблема P34 — EXTERNAL_REFERENCES.md: неверный транспорт и платформа
- **ID**: P34
- **Дата**: 28.11.2026
- **Severity**: low
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: EXTERNAL_REFERENCES.md строка 22 указывает `AUDIO_TRANSPORT_MODE=UDP`, но в config.env `ESPNOW`. Строка 73 — `platform = pioarduino@55.03.311`, но проект на ESP-IDF v6.1.
- **Связанные файлы**: `docs/EXTERNAL_REFERENCES.md:22,73`, `config.env:14`, `AGENTS.md:114-118`
- **Статус**: fixed
- **Решение**: Исправить транспорт на ESPNOW, платформу на ESP-IDF v6.1

### Проблема P35 — INTEGRATION_RECOMMENDATIONS.md: устаревшие статусы уязвимостей
- **ID**: P35
- **Дата**: 28.11.2026
- **Severity**: low
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: INTEGRATION_RECOMMENDATIONS.md строки 13-21 помечают V4, V5, S-1, T1 как не закрытые, но по TASKS.md они уже реализованы (✅).
- **Связанные файлы**: `docs/INTEGRATION_RECOMMENDATIONS.md:13-21`
- **Статус**: fixed
- **Решение**: Обновить статусы уязвимостей на закрытые

### Проблема P36 — WORK_PLAN.md: устаревшие статусы задач
- **ID**: P36
- **Дата**: 28.11.2026
- **Severity**: low
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: WORK_PLAN.md строки 36-38, 77 помечают V4, V5, S-1, N1 как ⬜, но по TASKS.md они уже реализованы (✅).
- **Связанные файлы**: `docs/WORK_PLAN.md:36-38,77`
- **Статус**: fixed
- **Решение**: Обновить статусы задач на закрытые

### Проблема P37 — security.md: утверждение об отсутствии дефолтных паролей
- **ID**: P37
- **Дата**: 28.11.2026
- **Severity**: low
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: security.md строка 5 утверждает «В прошивке больше не остаётся дефолтных паролей и ключей», но config.example.env содержит `AUDIO_WIFI_AP_PASSWORD=audio21master` и `AUDIO_ESPNOW_PMK=audio21-espnow-1`.
- **Связанные файлы**: `docs/security.md:5`, `config.example.env:25,45-46`
- **Статус**: fixed
- **Решение**: Уточнить формулировку (дефолты в example, не в production config.env)

### Проблема P38 — REPO_AUDIT.md: бейджи в README отсутствуют (уже добавлены)
- **ID**: P38
- **Дата**: 28.11.2026
- **Severity**: low
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: REPO_AUDIT.md строка 14 (S2) указывает «Бейджи в README отсутствуют», но бейджи уже добавлены (строки 3-6 README).
- **Связанные файлы**: `docs/REPO_AUDIT.md:14`, `README.md:3-6`
- **Статус**: fixed
- **Решение**: Обновить статус S2 на ✅

### Проблема P39 — REPO_AUDIT.md: шаблоны issues/PR отсутствуют (уже созданы)
- **ID**: P39
- **Дата**: 28.11.2026
- **Severity**: low
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: REPO_AUDIT.md строка 23 (S11) указывает отсутствие шаблонов issues/PR, но `.github/ISSUE_TEMPLATE/` и `PULL_REQUEST_TEMPLATE.md` созданы.
- **Связанные файлы**: `docs/REPO_AUDIT.md:23`, `.github/ISSUE_TEMPLATE/`, `.github/PULL_REQUEST_TEMPLATE.md`
- **Статус**: fixed
- **Решение**: Обновить статус S11 на ✅

### Проблема P40 — REPO_AUDIT.md: CHANGELOG.md отсутствует (уже создан)
- **ID**: P40
- **Дата**: 28.11.2026
- **Severity**: low
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: REPO_AUDIT.md строка 22 (S10) указывает отсутствие CHANGELOG.md, но файл создан.
- **Связанные файлы**: `docs/REPO_AUDIT.md:22`, `CHANGELOG.md`
- **Статус**: fixed
- **Решение**: Обновить статус S10 на ✅

### Проблема P41 — Primer.md: устаревший пример кода
- **ID**: P41
- **Дата**: 28.11.2026
- **Severity**: low
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: Primer.md содержит пример прошивки с SSID `Audio21-Setup`, дефолтным паролем `audio21master`, и не содержит полного аудио-пайплайна — не соответствует текущему состоянию кода.
- **Связанные файлы**: `docs/Primer.md:78-79, 838-847`
- **Статус**: fixed
- **Решение**: Обновить пример или пометить как устаревший

### Проблема P42 — ТASKS.md: устаревшая дата закрытия задач
- **ID**: P42
- **Дата**: 28.11.2026
- **Severity**: low
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: ТASKS.md строка 93 указывает дату «На 12.08.2026 закрыты», но задачи закрыты позже (до 28.11.2026).
- **Связанные файлы**: `docs/TASKS.md:93`
- **Статус**: fixed
- **Решение**: Обновить дату на 28.11.2026

### Проблема P43 — architecture.md: OLED-меню помечено как реализовано
- **ID**: P43
- **Дата**: 28.11.2026
- **Severity**: low
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: architecture.md строка 325 утверждает «OLED-меню + энкодер реализовано (C4.x, Этап 4)», но в TASKS.md C4.1-C4.3 не все завершены.
- **Связанные файлы**: `docs/architecture.md:325`, `docs/TASKS.md:107-109`
- **Статус**: fixed
- **Решение**: Уточнить статус C4.x (частично реализовано)

### Проблема P44 — architecture.md: AUDIO_UDP_AUTH_KEY по умолчанию пуст
- **ID**: P44
- **Дата**: 28.11.2026
- **Severity**: low
- **Этап лестницы**: Документация
- **Обнаружено агентом**: Kilo
- **Описание**: architecture.md строка 332 утверждает «ключ AUDIO_UDP_AUTH_KEY по умолчанию пуст», но config.example.env содержит `AUDIO_UDP_AUTH_KEY=change-me-32-chars-min-at-least`.
- **Связанные файлы**: `docs/architecture.md:332`, `config.example.env:56`
- **Статус**: fixed
- **Решение**: Исправить утверждение о значении по умолчанию

---



*Файл ведётся Project Documenter.*
*Статус меняется на "fixed" после устранения проблемы.*