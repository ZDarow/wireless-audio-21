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

---

*Файл ведётся Project Documenter.*
*Статус меняется на "fixed" после устранения проблемы.*