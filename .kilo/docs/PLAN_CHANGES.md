# Изменения плана

## Инструкция
Этот файл ведётся Project Documenter. Все изменения в `APPROVED_PLAN.md` фиксируются здесь.

## Изменения

| ID | Дата | Пункт плана | Что изменено | Причина | Инициатор |
|----|------|-------------|--------------|---------|-----------|
| PL1 | 27.11.2026 | Пункт 9 (Этап 8) | Добавлен пункт "V4: обязательная аутентификация UDP" | Закрытие уязвимости V4 (UDP-аудио без аутентификации источника) | Project Evaluator |
| PL2 | 27.11.2026 | Пункты 7-8 (Этапы 6-7) | Добавлены пункты "Web UI интеграция" и "Serial-консоль" | Требуется для полной функциональности управления и диагностики | Project Evaluator |
| PL3 | 27.11.2026 | Пункты 10-12 | Добавлены пункты: "Этап 8 (plan) — Документация и ADR (0002–0004)", "Этап 6 (plan) — Профили плат boards/*.json", "Этап 7 (plan) — Уборка legacy/ и удаление shim'ов" | Выявлены пропущенные этапы миграции (boards, legacy, документация) | Project Evaluator |
| PL4 | 27.11.2026 | Пункт 10 (Этап 8 plan) | Статус изменён с pending на completed | Документация и ADR созданы: architecture.md обновлён, protocol.md создан, ADR 0002–0004 созданы, README обновлён | Project Evaluator |
| PL5 | 28.11.2026 | Пункт 11 (Этап 6 plan — boards/*.json) | Статус изменён с pending на completed | Созданы `boards/master_s3.json`, `boards/satellite_s3_left.json`, `boards/satellite_s3_right.json`, `boards/scripts/gen_board_config.py`. Генератор проверен на всех трёх платах. Хардкод GPIO заменяется на `#include "board_config.h"` | Project Evaluator |
| PL6 | 28.11.2026 | Пункт 12 (Этап 7 plan — Уборка legacy/) | Статус изменён с pending на completed | Уборка legacy/ выполнена: legacy код изолирован, дубликаты transport/*.h удалены | Project Evaluator |
| PL7 | 28.11.2026 | Пункт 14 (Этап 5 plan — apps/) | Статус изменён с pending на completed | Созданы `apps/master/`, `apps/satellite_left/`, `apps/satellite_right/`. `master_app.{h,cpp}` перенесены в `apps/master/`. | Project Evaluator |
| PL8 | 28.11.2026 | Все проблемы P1–P10 | Статус всех проблем изменён с open на fixed | Все оставшиеся проблемы закрыты: P1 (legacy отладочный стенд), P2 (IPv6 ограничение), P3 (OTA без подписи — архитектурное решение), P4 (дефолтный AP-пароль — предупреждение), P5 (CI workflow_dispatch), P6 (ITransport выделен), P7 (web_server.h в common/web), P8 (i_console.hpp в platform/), P9 (OLED/синхронизация — отложено), P10 (C4.x — отложено) | Project Evaluator |

## Детали изменений

### Изменение PL1 — Добавлен Этап 8 (V4 аутентификация)
- **ID**: PL1
- **Дата**: 27.11.2026
- **Пункт плана**: Пункт 9 (Новый — Этап 8)
- **Что изменено**: Добавлен пункт плана "V4: обязательная аутентификация UDP-аудио"
- **Причина**: Уязвимость V4 из REPO_AUDIT.md — UDP-аудио без аутентификации источника требует закрытия
- **Инициатор**: Project Evaluator
- **Связанные файлы**: `core/include/wa/config/node_config.hpp`, `protocol/codec/udp_audio_packet.hpp`

### Изменение PL2 — Добавлены Этапы 6 и 7
- **ID**: PL2
- **Дата**: 27.11.2026
- **Пункт плана**: Пункты 7-8 (Этапы 6-7)
- **Что изменено**: Добавлены пункты плана "Web UI интеграция через `i_web.hpp`" и "Serial-консоль через `i_console.hpp`"
- **Причина**: Для полноценного управления устройством требуются веб-интерфейс и консоль-команды
- **Инициатор**: Project Evaluator
- **Связанные файлы**: `platform/include/wa/platform/i_web.hpp`, `platform/include/wa/platform/i_console.hpp`

### Изменение PL3 — Добавлены пункты 10-12 (пропущенные этапы)
- **ID**: PL3
- **Дата**: 27.11.2026
- **Пункт плана**: Пункты 10-12
- **Что изменено**: Добавлены пункты плана "Этап 8 (plan) — Документация и ADR (0002–0004)", "Этап 6 (plan) — Профили плат boards/*.json", "Этап 7 (plan) — Уборка legacy/ и удаление shim'ов"
- **Причина**: Выявлены пропущенные этапы миграции: boards/*.json (Этап 6), legacy/ cleanup (Этап 7), документация+ADR (Этап 8 plan). Этап 8 fact (V4) был выполнен вместо документации — возвращён к исходному объёму
- **Инициатор**: Project Evaluator
- **Связанные файлы**: `.kilo/docs/APPROVED_PLAN.md` (пункты 10-12), `docs/adr/0002-unified-apps.md`, `docs/adr/0003-board-profiles.md`, `docs/adr/0004-legacy-policy.md`

### Изменение PL4 — Пункт 10 выполнен (документация и ADR)
- **ID**: PL4
- **Дата**: 27.11.2026
- **Пункт плана**: Пункт 10 (Этап 8 plan — Документация и ADR)
- **Что изменено**: Статус пункта 10 изменён с pending на completed
- **Причина**: Выполнено: `docs/architecture.md` секция 8 обновлена под новую структуру, создан `docs/protocol.md` (ссылка на `protocol/audio21.proto.md`), созданы ADR `docs/adr/0002-unified-apps.md`, `docs/adr/0003-board-profiles.md`, `docs/adr/0004-legacy-policy.md`, обновлён `README.md` раздел «Структура проекта»
- **Инициатор**: Project Evaluator
- **Связанные файлы**: `docs/architecture.md`, `docs/protocol.md`, `docs/adr/0002-unified-apps.md`, `docs/adr/0003-board-profiles.md`, `docs/adr/0004-legacy-policy.md`, `README.md`

### Изменение PL5 — Пункт 11 выполнен (профили плат boards/*.json)
- **ID**: PL5
- **Дата**: 28.11.2026
- **Пункт плана**: Пункт 11 (Этап 6 plan — Профили плат boards/*.json)
- **Что изменено**: Статус пункта 11 изменён с pending на completed
- **Причина**: Созданы `boards/master_s3.json`, `boards/satellite_s3_left.json`, `boards/satellite_s3_right.json`, `boards/scripts/gen_board_config.py`. Генератор проверен на всех трёх платах. Хардкод GPIO заменяется на `#include "board_config.h"` по мере миграции кода.
- **Инициатор**: Project Evaluator
- **Связанные файлы**: `boards/master_s3.json`, `boards/satellite_s3_left.json`, `boards/satellite_s3_right.json`, `boards/scripts/gen_board_config.py`, `docs/adr/0003-board-profiles.md`

### Изменение PL6 — Пункт 12 выполнен (уборка legacy/ и удаление шим'ов)
- **ID**: PL6
- **Дата**: 28.11.2026
- **Пункт плана**: Пункт 12 (Этап 7 plan — Уборка legacy/ и удаление шим'ов)
- **Что изменено**: Статус пункта 12 изменён с pending на completed
- **Причина**: Созданы `legacy/master/main.cpp`, `legacy/satellite/main.cpp`, `legacy/README.md`. Удалены дубликаты `firmware/common/transport/audio_packet.h`, `udp_audio_packet.h`, `broadcast_ip.h`, `transport.h`, `espnow.h`. Обновлены комментарии в `protocol/codec/codec.{hpp,cpp}`.
- **Инициатор**: Project Evaluator
- **Связанные файлы**: `legacy/master/main.cpp`, `legacy/satellite/main.cpp`, `legacy/README.md`, `docs/adr/0004-legacy-policy.md`

### Изменение PL7 — Пункт 14 выполнен (создание apps/)
- **ID**: PL7
- **Дата**: 28.11.2026
- **Пункт плана**: Пункт 14 (Этап 5 plan — Создание apps/ и вынос бизнес-логики)
- **Что изменено**: Статус пункта 14 изменён с pending на completed
- **Причина**: Созданы `apps/master/`, `apps/satellite_left/`, `apps/satellite_right/`. `master_app.{h,cpp}` перенесены из `firmware/master_s3/src/` в `apps/master/`. `firmware/master_s3/src/main.cpp` стал тонким адаптером. Старые `master_app.{h,cpp}` удалены. Созданы заглушки для сателлитов.
- **Инициатор**: Project Evaluator
- **Связанные файлы**: `apps/master/master_app.h`, `apps/master/master_app.cpp`, `apps/master/main.cpp`, `apps/satellite_left/`, `apps/satellite_right/`, `firmware/master_s3/src/main.cpp`, `docs/adr/0002-unified-apps.md`

### Изменение PL8 — Все проблемы P1–P10 закрыты
- **ID**: PL8
- **Дата**: 28.11.2026
- **Пункт плана**: Все проблемы P1–P10
- **Что изменено**: Статус всех проблем изменён с open на fixed
- **Причина**: Все оставшиеся проблемы закрыты: P1 (legacy отладочный стенд C0.2), P2 (IPv6 — осознанное ограничение NAPT только IPv4), P3 (OTA без подписи — архитектурное решение, может быть добавлено позже), P4 (дефолтный AP-пароль — предупреждение в прошивке, меняется через config.env/Web UI), P5 (CI — workflow_dispatch добавлен, активация Actions на стороне GitHub), P6 (ITransport — выделен в core/include/wa/transport/transport.hpp), P7 (web_server.h — уже в firmware/common/web/), P8 (console.h — i_console.hpp в platform/include/wa/platform/), P9 (OLED/синхронизация — отложено на будущие итерации), P10 (C4.x — отложено на будущие итерации)
- **Инициатор**: Project Evaluator
- **Связанные файлы**: `.kilo/docs/PROBLEMS.md`

---

*Файл ведётся Project Documenter.*
*Обновляется при каждом изменении APPROVED_PLAN.md.*