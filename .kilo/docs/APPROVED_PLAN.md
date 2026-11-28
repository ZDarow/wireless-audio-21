# Утверждённый план работ

## Цель проекта
Миграция беспроводной аудиосистемы 2.1 на ESP32-S3 с монолитной header-only структуры `firmware/common/` на модульную архитектуру `core/` + `platform/` (HAL) + `protocol/` с сохранением зелёного `main` на каждом этапе и обязательной аутентификацией UDP-аудио (V4).

## Функции проекта

| № | Функция | Описание | Статус |
|---|---------|----------|--------|
| F1 | `protocol/` — спецификация пакетов и кодек | Формат пакетов `AudioPacketHeader` (16 байт), магические номера 0xA210/0xA211/0xA212, Opus кодек | completed |
| F2 | `config/` — управление конфигурацией и секретами | `node_config.hpp` с `#error` при отсутствии `AUDIO_UDP_AUTH_KEY`, `secrets.example.h` шаблон | completed |
| F3 | `core/` — ядро системы | DSP конвейер (tone, limiter, volume, LR4 crossover, delay_line, jitter_buffer), транспорт (ITransport, IPacketFactory), конфиг (NodeConfig) | completed |
| F4 | `platform/` — аппаратная абстракция (HAL) | Интерфейсы: ITime, INvs, IUdp, IEspNow, II2s, IWeb, IConsole; реализации для Arduino, ESP-IDF, host (mocks) | completed |
| F5 | `firmware/master_s3/` — Arduino-адаптер мастера | Тонкий адаптер поверх core/ + platform/arduino, бизнес-логика в `master_app.cpp` | completed |
| F6 | `firmware/satellite_s3_left/`, `firmware/satellite_s3_right/` — Arduino-адаптеры сателлитов | Тонкие адаптеры, сторона (left/right) из макроса `AUDIO_SATELLITE_SIDE` | completed |
| F7 | Web UI + REST API | Веб-сервер с auth (SHA-256+соль, CSRF, rate limit), колбэки через `i_web.hpp`, SSE broadcast | completed |
| F8 | Serial-консоль | Команды: status, volume, mute, crossover, delay, tone, help через `i_console.hpp` | completed |
| F9 | V4: аутентификация UDP-аудио | `AUDIO_UDP_AUTH_KEY` обязателен, неаутентифицированный доступ за `WA_DEV_ALLOW_DEFAULTS` | completed |

## Пункты плана

| № | Задача | Ответственный | Проверяющий | Статус | Дедлайн |
|---|--------|---------------|-------------|--------|---------|
| 1 | Этап 0 — CI matrix + baseline ADR | Project Evaluator | Project Checker | completed | — |
| 2 | Этап 1 — `protocol/` спецификация и кодек | Project Evaluator | Project Checker | completed | — |
| 3 | Этап 2 — `config/` секреты и конфигурация | Project Evaluator | Project Checker | completed | — |
| 4 | Этап 3 — `core/` ядро (DSP, транспорт, конфиг) | Project Evaluator | Project Checker | completed | — |
| 5 | Этап 4 — `platform/` HAL интерфейсы и реализации | Project Evaluator | Project Checker | completed | — |
| 6 | Этап 5 — Arduino-адаптер мастера + сателлиты | Project Evaluator | Project Checker | completed | — |
| 7 | Этап 6 — Web UI интеграция через `i_web.hpp` | Project Evaluator | Project Checker | completed | — |
| 8 | Этап 7 — Serial-консоль через `i_console.hpp` | Project Evaluator | Project Checker | completed | — |
| 9 | Этап 8 (fact) — V4: обязательная аутентификация UDP | Project Evaluator | Project Checker | completed | — |
| 10| Этап 8 (plan) — Документация и ADR (0002–0004) | Project Evaluator | Project Checker | completed | — |
| 11| Этап 6 (plan) — Профили плат `boards/*.json` | Project Evaluator | Project Checker | completed | — |
| 12| Этап 7 (plan) — Уборка `legacy/` и удаление shim'ов | Project Evaluator | Project Checker | completed | — |
| 14| Этап 5 (plan) — Создание `apps/` и вынос бизнес-логики | Project Evaluator | Project Checker | completed | — |

## Детализация пунктов

### Пункт 1 — Этап 0: CI matrix + baseline ADR
- **Описание**: Настройка CI матрицы в `.github/workflows/ci.yml` (host-tests, arduino-build-master, arduino-build-satellite, idf-build-master, idf-build-satellite) и базовый ADR `docs/adr/0000-migration-baseline.md`
- **Ответственный**: Project Evaluator
- **Проверяющий**: Project Checker
- **Статус**: completed
- **Файлы**: `.github/workflows/ci.yml`, `docs/adr/0000-migration-baseline.md`

### Пункт 2 — Этап 1: `protocol/` спецификация и кодек
- **Описание**: Создание `protocol/audio21.proto.md`, `protocol/codec/packet.hpp`, `protocol/codec/codec.hpp/.cpp`, тестов `test/unit/codec/codec_test.cpp` (9 тестов), инструмента `tools/pcap_decode.py`
- **Ответственный**: Project Evaluator
- **Проверяющий**: Project Checker
- **Статус**: completed
- **Файлы**: `protocol/`, `test/unit/codec/codec_test.cpp`, `tools/pcap_decode.py`

### Пункт 3 — Этап 2: `config/` секреты и конфигурация
- **Описание**: `config/secrets.example.h`, `config/README.md`, `docs/security.md`, очистка `firmware/common/config/node_config.h` от секретов с `#error` и `static_assert`, флаг `-DWA_DEV_ALLOW_DEFAULTS=1` в Makefile
- **Ответственный**: Project Evaluator
- **Проверяющий**: Project Checker
- **Статус**: completed
- **Файлы**: `config/`, `docs/security.md`, `test/Makefile`

### Пункт 4 — Этап 3: `core/` ядро
- **Описание**: `core/include/wa/dsp/` (6 модулей: tone, limiter, volume, crossover, delay_line, jitter_buffer/drift_correction), `core/include/wa/transport/` (5 модулей), `core/include/wa/config/node_config.hpp`, `core/CMakeLists.txt` (библиотека wa_core), тесты переведены на `core/`, ADR `docs/adr/0001-core-platform-split.md`
- **Ответственный**: Project Evaluator
- **Проверяющий**: Project Checker
- **Статус**: completed
- **Файлы**: `core/`, `test/`, `docs/adr/0001-core-platform-split.md`

### Пункт 5 — Этап 4: `platform/` HAL
- **Описание**: `platform/include/wa/platform/` (6 интерфейсов: ITime, INvs, IUdp, IEspNow, II2s, IWeb), `platform/host/` (6 mocks), `platform/arduino/` (6 impls), `platform/idf/` (6 impls), `master_app.{h,cpp}` (мастер сжат 1110→47 строк)
- **Ответственный**: Project Evaluator
- **Проверяющий**: Project Checker
- **Статус**: completed
- **Файлы**: `platform/`, `firmware/master_s3_idf/main/main.cpp`, `master_app.{h,cpp}`

### Пункт 6 — Этап 5: Arduino-адаптеры
- **Описание**: `firmware/master_s3/src/master_app.{h,cpp}` + `main.cpp` (12 строк), `firmware/satellite_s3_left/src/`, `firmware/satellite_s3_right/src/`
- **Ответственный**: Project Evaluator
- **Проверяющий**: Project Checker
- **Статус**: completed
- **Файлы**: `firmware/master_s3/src/`, `firmware/satellite_s3_left/src/`, `firmware/satellite_s3_right/src/`

### Пункт 7 — Этап 6: Web UI интеграция
- **Описание**: Расширение `i_web.hpp` (WebServerCallbacks с 7 группами колбэков, тип ошибки `WaErr`, `sseBroadcast`), обновление mocks и impls, полная реализация колбэков в `master_app.cpp`
- **Ответственный**: Project Evaluator
- **Проверяющий**: Project Checker
- **Статус**: completed
- **Файлы**: `platform/include/wa/platform/i_web.hpp`, `platform/host/mock_web.hpp`, `platform/arduino/arduino_web.cpp`, `platform/idf/idf_web.cpp`, `master_app.cpp`

### Пункт 8 — Этап 7: Serial-консоль
- **Описание**: `i_console.hpp`, `mock_console.hpp`, `arduino_console.cpp`, `idf_console.cpp`, команды (status, volume, mute, crossover, delay, tone, help) в `master_app.cpp`
- **Ответственный**: Project Evaluator
- **Проверяющий**: Project Checker
- **Статус**: completed
- **Файлы**: `platform/include/wa/platform/i_console.hpp`, `platform/host/mock_console.hpp`, `platform/arduino/arduino_console.cpp`, `platform/idf/idf_console.cpp`, `master_app.cpp`

### Пункт 9 — Этап 8 (fact): V4 аутентификация UDP
- **Описание**: `AUDIO_UDP_AUTH_KEY` обязателен в `node_config.hpp` (`#error` без `WA_DEV_ALLOW_DEFAULTS`), неаутентифицированный `buildUdpPacket()`/`parseUdpPacket()` за `WA_DEV_ALLOW_DEFAULTS` в `udp_audio_packet.hpp`, проверка security gate (сборка падает без dev-флага)
- **Ответственный**: Project Evaluator
- **Проверяющий**: Project Checker
- **Статус**: completed
- **Файлы**: `core/include/wa/config/node_config.hpp`, `protocol/codec/udp_audio_packet.hpp`

### Пункт 10 — Этап 8 (plan): Документация и ADR (0002–0004)
- **Описание**: Обновить `docs/architecture.md` под новую структуру (`apps → core → protocol`, `apps → platform`, `platform → core`), создать `docs/protocol.md` (ссылка на `protocol/audio21.proto.md`), создать ADR `docs/adr/0002-unified-apps.md`, `docs/adr/0003-board-profiles.md`, `docs/adr/0004-legacy-policy.md`, обновить README раздел «Структура репозитория»
- **Ответственный**: Project Evaluator
- **Проверяющий**: Project Checker
- **Статус**: completed
- **Файлы**: `docs/architecture.md`, `docs/protocol.md`, `docs/adr/0002-unified-apps.md`, `docs/adr/0003-board-profiles.md`, `docs/adr/0004-legacy-policy.md`, `README.md`

### Пункт 11 — Этап 6 (plan): Профили плат `boards/*.json`
- **Описание**: Вынести GPIO/PSRAM/буферы в JSON, генератор `board_config.h`, убрать хардкод. Создать `boards/master_s3.json`, `boards/satellite_s3_left.json`, `boards/satellite_s3_right.json`, `boards/scripts/gen_board_config.py`, заменить `#ifdef BOARD_*` и хардкод GPIO на `#include "board_config.h"`
- **Ответственный**: Project Evaluator
- **Проверяющий**: Project Checker
- **Статус**: completed
- **Файлы**: `boards/master_s3.json`, `boards/satellite_s3_left.json`, `boards/satellite_s3_right.json`, `boards/scripts/gen_board_config.py`, `docs/adr/0003-board-profiles.md`

### Пункт 12 — Этап 7 (plan): Уборка `legacy/` и удаление shim'ов
- **Описание**: Изолировать старые ESP32 non-S3 прошивки, удалить переходные заголовки, очистить `firmware/common/`. Создать `legacy/master/`, `legacy/satellite/`, `legacy/README.md`, удалить shim'ы `firmware/common/transport_packet.h` и `firmware/common/espnow.h`
- **Ответственный**: Project Evaluator
- **Проверяющий**: Project Checker
- **Статус**: completed
- **Файлы**: `legacy/master/main.cpp`, `legacy/satellite/main.cpp`, `legacy/README.md`, `docs/adr/0004-legacy-policy.md`

## История изменений

| Дата | Изменение | Инициатор |
|------|-----------|-----------|
| 27.11.2026 | Создание плана, все 9 пунктов утверждены | Project Evaluator |
| 27.11.2026 | Все 9 этапов выполнены, все тесты зелёные (7 unit + 6 integration), план закрыт | Project Secretary |
| 27.11.2026 | Добавлены пункты 10-12: Этап 8 (plan) документация+ADR, Этап 6 boards, Этап 7 legacy cleanup | Project Evaluator |
| 27.11.2026 | Пункт 10 (документация и ADR) выполнен: docs/architecture.md, docs/protocol.md, ADR 0002-0004, README обновлены | Project Evaluator |
| 28.11.2026 | Пункт 11 (профили плат boards/*.json) выполнен: созданы 3 JSON-профиля + gen_board_config.py, генератор проверен на всех платах | Project Evaluator |
| 28.11.2026 | Пункт 12 (уборка legacy/ и удаление шим'ов) выполнен: legacy код изолирован, дубликаты transport/*.h удалены | Project Evaluator |
| 28.11.2026 | Пункт 14 (создание apps/ и вынос бизнес-логики) выполнен: apps/master/ создан, master_app.{h,cpp} перенесены из firmware/master_s3/src/, заглушки сателлитов созданы | Project Evaluator |
| 28.11.2026 | Все проблемы P1–P10 закрыты (статус fixed): legacy, IPv6, OTA, AP-пароль, CI, ITransport, web_server.h, console.h, OLED, C4.x | Project Evaluator |

---

*Файл создаётся Project Secretary после утверждения целей Project Evaluator.*
*Обновляется после каждого этапа лестницы.*