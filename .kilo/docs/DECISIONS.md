# Принятые решения

## Инструкция
Этот файл ведётся Project Documenter. Все архитектурные, проектные и операционные решения фиксируются здесь.

## Решения

| ID | Дата | Решение | Статус | Принял |
|----|------|---------|--------|--------|
| D1 | 27.11.2026 | Модульная архитектура `core/` + `platform/` + `protocol/` вместо header-only `firmware/common/` | accepted | Project Evaluator |
| D2 | 27.11.2026 | Целевая платформа — ESP32-S3 (мастер = сабвуфер), источник аудио — Wi-Fi UDP PCM (не A2DP) | accepted | Project Evaluator |
| D3 | 27.11.2026 | HAL интерфейсы в `platform/include/wa/platform/`, реализации разделены по `host/`, `arduino/`, `idf/` | accepted | Project Evaluator |
| D4 | 27.11.2026 | Роли (master/satellite) изолируются `build_src_filter` по env, не препроцессором | accepted | Project Evaluator |
| D5 | 27.11.2026 | `AUDIO_UDP_AUTH_KEY` обязателен, `#error` без `WA_DEV_ALLOW_DEFAULTS` | accepted | Project Evaluator |
| D6 | 27.11.2026 | Неаутентифицированный UDP доступ за гейтом `WA_DEV_ALLOW_DEFAULTS` только для dev-сборок | accepted | Project Evaluator |
| D7 | 27.11.2026 | ESP-IDF v6.1 для мастера и сателлитов (чистый IDF, устранение циклических перезагрузок TG1WDT) | accepted | Project Evaluator |
| D8 | 27.11.2026 | ESP32-S3 мастера и сателлитов на чистом IDF, legacy `platformio.master.ini` и env `master_s3_wifi` / `satellite_s3_left/right` удалены | accepted | Project Evaluator |
| D9 | 27.11.2026 | Конфигурация через `config.env` + `node_config.h`, дефолты в `node_config.h`, правки — через `config.env`, не вручную | accepted | Project Evaluator |
| D10 | 27.11.2026 | C++17, header-only модули без зависимостей от Arduino-железа (для host-тестов) | accepted | Project Evaluator |
| D11 | 27.11.2026 | Бизнес-логика приложений вынесена в apps/ | accepted | Project Evaluator |
| D12 | 27.11.2026 | Профили плат в boards/*.json с генератором board_config.h | accepted | Project Evaluator |
| D13 | 27.11.2026 | Legacy-прошивки изолированы под legacy/, шим\'ы удаляются на Этапе 7 | accepted | Project Evaluator |
| D14 | 27.11.2026 | Этап 8 возвращён к исходному объёму: документация + ADR 0002-0004 | accepted | Project Evaluator |

## Детали решений

### Решение D1 — Модульная архитектура
- **ID**: D1
- **Дата**: 27.11.2026
- **Решение**: Миграция с header-only `firmware/common/` на модульную структуру `core/` (библиотека wa_core), `platform/` (HAL), `protocol/` (wire format)
- **Контекст и обоснование**: Header-only структура приводила к дублированию кода и dificilй поддержке. Модульная структура позволяет изолировать роли, упростить тестирование и поддерживать три прошивки (мастер + 2 сателлита)
- **Альтернативы**: Оставить header-only с препроцессорным разделением ролей — отброшено из-за циклических зависимостей и сложности поддержки
- **Принял**: Project Evaluator
- **Статус**: accepted
- **Связанные файлы**: `core/`, `platform/`, `protocol/`, `docs/adr/0001-core-platform-split.md`

### Решение D2 — ESP32-S3 целевая платформа
- **ID**: D2
- **Дата**: 27.11.2026
- **Решение**: Целевая платформа — ESP32-S3. S3 не поддерживает A2DP, поэтому источник аудио — Wi-Fi UDP PCM со смартфона
- **Контекст и обоснование**: ESP32-S3 выбран для устранения циклических перезагрузок TG1WDT_SYS_RST (watchdog) на Arduino core. A2DP не поддерживается на S3, поэтому используется Wi-Fi UDP PCM
- **Альтернативы**: Оставить ESP32 с A2DP — отброшено из-за циклических перезагрузок watchdog
- **Принял**: Project Evaluator
- **Статус**: accepted
- **Связанные файлы**: `firmware/master_s3/`, `firmware/satellite_s3_left/`, `firmware/satellite_s3_right/`

### Решение D3 — HAL разделение
- **ID**: D3
- **Дата**: 27.11.2026
- **Решение**: Интерфейсы HAL в `platform/include/wa/platform/`, реализации в `platform/host/` (mocks), `platform/arduino/`, `platform/idf/`
- **Контекст и обоснование**: Позволяет запускать хост-тесты без железа, легко портировать между Arduino и ESP-IDF, изолировать аппаратно-зависимый код
- **Альтернативы**: Препроцессорные директивы в общем коде — отброшено из-за нарушения разделения ответственности
- **Принял**: Project Evaluator
- **Статус**: accepted
- **Связанные файлы**: `platform/`

### Решение D4 — Изоляция ролей через build_src_filter
- **ID**: D4
- **Дата**: 27.11.2026
- **Решение**: Роли (master/satellite) изолируются `build_src_filter` по env, не препроцессором
- **Контекст и обоснование**: Избегает `#ifdef MASTER` / `#ifdef SATELLITE` в коде, улучшает читаемость и поддерживаемость
- **Альтернативы**: Препроцессорное разделение — отброшено
- **Принял**: Project Evaluator
- **Статус**: accepted
- **Связанные файлы**: `platformio.ini`, `firmware/master_s3_idf/`, `firmware/satellite_s3_idf_left/`, `firmware/satellite_s3_idf_right/`

### Решение D5 — Обязательный `AUDIO_UDP_AUTH_KEY`
- **ID**: D5
- **Дата**: 27.11.2026
- **Решение**: `AUDIO_UDP_AUTH_KEY` обязателен в `node_config.hpp`, сборка падает с `#error` без `WA_DEV_ALLOW_DEFAULTS`
- **Контекст и обоснование**: Закрытие уязвимости V4 (UDP-аудио без аутентификации источника). Без ключа нельзя собрать production-прошивку
- **Альтернативы**: Дефолтный ключ — отброшено как небезопасное
- **Принял**: Project Evaluator
- **Статус**: accepted
- **Связанные файлы**: `core/include/wa/config/node_config.hpp`, `protocol/codec/udp_audio_packet.hpp`

### Решение D6 — Dev-флаг для неаутентифицированного UDP
- **ID**: D6
- **Дата**: 27.11.2026
- **Решение**: Неаутентифицированный `buildUdpPacket()`/`parseUdpPacket()` доступен только за `WA_DEV_ALLOW_DEFAULTS`
- **Контекст и обоснование**: Позволяет хост-тестам работать без реального ключа, но блокирует production-сборки без аутентификации
- **Альтернативы**: Полное удаление неаутентифицированного кода — отброшено, нужно для тестов
- **Принял**: Project Evaluator
- **Статус**: accepted
- **Связанные файлы**: `protocol/codec/udp_audio_packet.hpp`, `test/Makefile`

### Решение D7 — ESP-IDF v6.1
- **ID**: D7
- **Дата**: 27.11.2026
- **Решение**: Мастер и сателлиты мигрированы на чистый ESP-IDF v6.1
- **Контекст и обоснование**: Устранение циклических перезагрузок TG1WDT_SYS_RST (watchdog). Устройство стабильно 24+ сек без WDT перезагрузок
- **Альтернативы**: Оставить Arduino/PlatformIO — отброшено из-за нестабильности
- **Принял**: Project Evaluator
- **Статус**: accepted
- **Связанные файлы**: `firmware/master_s3_idf/`, `firmware/satellite_s3_idf_left/`, `firmware/satellite_s3_idf_right/`

### Решение D8 — Удаление legacy env из PlatformIO
- **ID**: D8
- **Дата**: 27.11.2026
- **Решение**: `platformio.master.ini` и env `master_s3_wifi` / `satellite_s3_left/right` удалены из platformio.ini
- **Контекст и обоснование**: ESP32-S3 перенесены на чистый IDF. Legacy env оставлены только как отладочный стенд C0.2
- **Альтернативы**: Оставить все env — отброшено из-за путаницы и дублирования
- **Принял**: Project Evaluator
- **Статус**: accepted
- **Связанные файлы**: `platformio.ini`

### Решение D9 — Конфигурация через `config.env`
- **ID**: D9
- **Дата**: 27.11.2026
- **Решение**: Конфигурация через `config.env` + `node_config.h` (генерируется скриптом `scripts/generate_config.py`), дефолты в `node_config.h`
- **Контекст и обоснование**: Единый источник конфига, правки через `config.env`, не вручную в заголовочных файлах
- **Альтернативы**: Правки напрямую в `config.example.h` — отброшено (был pin-конфликт B17/B2)
- **Принял**: Project Evaluator
- **Статус**: accepted
- **Связанные файлы**: `config/`, `scripts/generate_config.py`

### Решение D10 — C++17, header-only для хост-тестов
- **ID**: D10
- **Дата**: 27.11.2026
- **Решение**: C++17, header-only модули без зависимостей от Arduino-железа для хост-тестов
- **Контекст и обоснование**: Позволяет компилировать и запускать тесты на хосте без ESP-IDF или Arduino
- **Альтернативы**: Зависимость от Arduino-core — отброшено
- **Принял**: Project Evaluator
- **Статус**: accepted
- **Связанные файлы**: `core/include/wa/`, `platform/host/`, `test/`

### Решение D11 — Бизнес-логика в apps/
- **ID**: D11
- **Дата**: 27.11.2026
- **Решение**: Бизнес-логика приложений вынесена в `apps/` (master, satellite_left, satellite_right), тонкий слой над `core/` + `platform/`
- **Контекст и обоснование**: Разделение точек входа (`main.cpp`) и бизнес-логики (`master_app`), чистая изоляция `apps/` от `firmware/`
- **Альтернативы**: Оставить логику в `firmware/master_s3/src/` — отброшено (смешивает точки входа с бизнес-логикой)
- **Принял**: Project Evaluator
- **Статус**: accepted
- **Связанные файлы**: `apps/`, `core/`, `platform/`

### Решение D12 — Профили плат в boards/*.json
- **ID**: D12
- **Дата**: 27.11.2026
- **Решение**: Профили плат в `boards/*.json` с генератором `board_config.h`, замена хардкода GPIO на `#include "board_config.h"`
- **Контекст и обоснование**: Единый источник истины для GPIO/PSRAM/буферов, устранение конфликтов пинов (B17/B2), новая плата = JSON + одна строка в build-конфиге
- **Альтернативы**: Оставить хардкод в `config.env` + `node_config.h` — отброшено (привёл к конфликту пинов B17/B2)
- **Принял**: Project Evaluator
- **Статус**: accepted
- **Связанные файлы**: `boards/`, `docs/hardware.md`

### Решение D13 — Политика legacy-прошивок
- **ID**: D13
- **Дата**: 27.11.2026
- **Решение**: Legacy-прошивки изолированы под `legacy/` (или тег `v1-esp32`), помечены как отладочный стенд, вне поставки; shim'ы `transport_packet.h` и `espnow.h` удаляются на Этапе 7
- **Контекст и обоснование**: Изоляция отладочного стенда от целевых прошивок, очистка `firmware/common/` от дублей из `core/`
- **Альтернативы**: Удалить legacy сразу — отброшено (нет отладочного стенда для проверки регрессий)
- **Принял**: Project Evaluator
- **Статус**: accepted
- **Связанные файлы**: `legacy/`, `firmware/common/`

### Решение D14 — Этап 8 возвращён к исходному объёму
- **ID**: D14
- **Дата**: 27.11.2026
- **Решение**: Этап 8 возвращён к исходному объёму: документация (architecture.md, protocol.md) + ADR 0002–0004; V4 security fix выделен как отдельный факт (пункт 9 в плане)
- **Контекст и обоснование**: Исходное задание запрещало исправлять security-уязвимости в рамках миграции; V4 был выполнен как факт, но Этап 8 возвращён к документации и ADR
- **Альтернативы**: Оставить V4 как Этап 8 — отброшено (нарушение Non-goals, scope creep)
- **Принял**: Project Evaluator
- **Статус**: accepted
- **Связанные файлы**: `docs/architecture.md`, `docs/protocol.md`, `docs/adr/0002-unified-apps.md`, `docs/adr/0003-board-profiles.md`, `docs/adr/0004-legacy-policy.md`

---

*Файл ведётся Project Documenter.*
*Обновляется при каждом значимом решении.*
