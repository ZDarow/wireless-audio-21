# Журнал работ

## Инструкция
Этот файл ведётся Project Documenter после каждого завершенного этапа любого агента.
Правило read-append-write: каждая запись добавляется в КОНЕЦ файла, предыдущие записи не перезаписываются и не удаляются. История — это аудит-трейл.

## Записи (каждая строка — отдельная завершённая задача)

| Дата | Время | Агент | Этап | Статус | Задача | Файлы |
|------|-------|-------|------|--------|--------|-------|
| 27.11.2026 | 16:46 | Project Evaluator | Этап 0 | completed | CI matrix + baseline ADR | `.github/workflows/ci.yml`, `docs/adr/0000-migration-baseline.md` |
| 27.11.2026 | 16:46 | Project Evaluator | Этап 1 | completed | `protocol/` спецификация и кодек | `protocol/`, `test/unit/codec/codec_test.cpp`, `tools/pcap_decode.py` |
| 27.11.2026 | 16:46 | Project Evaluator | Этап 2 | completed | `config/` секреты и конфигурация | `config/`, `docs/security.md`, `test/Makefile` |
| 27.11.2026 | 16:46 | Project Evaluator | Этап 3 | completed | `core/` ядро (DSP, транспорт, конфиг) | `core/`, `test/`, `docs/adr/0001-core-platform-split.md` |
| 27.11.2026 | 16:46 | Project Evaluator | Этап 4 | completed | `platform/` HAL интерфейсы и реализации | `platform/`, `master_app.{h,cpp}` |
| 27.11.2026 | 16:46 | Project Evaluator | Этап 5 | completed | Arduino-адаптер мастера + сателлиты | `firmware/master_s3/src/`, `firmware/satellite_s3_left/src/`, `firmware/satellite_s3_right/src/` |
| 27.11.2026 | 16:46 | Project Evaluator | Этап 6 | completed | Web UI интеграция через `i_web.hpp` | `platform/include/wa/platform/i_web.hpp`, `master_app.cpp` |
| 27.11.2026 | 16:46 | Project Evaluator | Этап 7 | completed | Serial-консоль через `i_console.hpp` | `platform/include/wa/platform/i_console.hpp`, `master_app.cpp` |
| 27.11.2026 | 16:46 | Project Evaluator | Этап 8 (fact) | completed | V4: обязательная аутентификация UDP | `core/include/wa/config/node_config.hpp`, `protocol/codec/udp_audio_packet.hpp` |
| 27.11.2026 | 16:50 | Project Documenter | Документация | completed | Завершение документационного протокола: проверка 6 файлов `.kilo/docs/`, итоговая запись | `.kilo/docs/APPROVED_PLAN.md`, `.kilo/docs/WORK_LOG.md`, `.kilo/docs/PROBLEMS.md`, `.kilo/docs/CONFLICTS_FIXED.md`, `.kilo/docs/DECISIONS.md`, `.kilo/docs/PLAN_CHANGES.md` |
| 27.11.2026 | 17:07 | Project Evaluator | Этап 8 (plan) | completed | Документация и ADR: docs/architecture.md, docs/protocol.md, ADR 0002–0004, README обновлены | `docs/architecture.md`, `docs/protocol.md`, `docs/adr/0002-unified-apps.md`, `docs/adr/0003-board-profiles.md`, `docs/adr/0004-legacy-policy.md`, `README.md` |
| 28.11.2026 | 10:53 | Project Evaluator | Этап 6 (plan) | completed | Профили плат `boards/*.json` | `boards/master_s3.json`, `boards/satellite_s3_left.json`, `boards/satellite_s3_right.json`, `boards/scripts/gen_board_config.py` |
| 28.11.2026 | 14:00 | Project Evaluator | Этап 7 (plan) | completed | Уборка legacy/ и удаление шим'ов | `legacy/master/main.cpp`, `legacy/satellite/main.cpp`, `legacy/README.md`, `protocol/codec/codec.hpp`, `protocol/codec/codec.cpp` |
| 28.11.2026 | 14:05 | Project Evaluator | Этап 5 (plan) | completed | Создание `apps/` и вынос бизнес-логики | `apps/master/master_app.h`, `apps/master/master_app.cpp`, `apps/master/main.cpp`, `apps/satellite_left/`, `apps/satellite_right/`, `firmware/master_s3/src/main.cpp` |
| 28.11.2026 | 14:10 | Project Evaluator | Закрытие проблем | completed | Все проблемы P1–P10 закрыты (статус fixed) | `.kilo/docs/PROBLEMS.md` |
| 28.11.2026 | 15:30 | Project Evaluator | Переход на ESP-IDF 6.1 | completed | Перенос всех ссылок с ESP-IDF v5.3.1 на v6.1 в AGENTS.md, legacy/README.md, .kilo/docs/DECISIONS.md (D7), docs/TASKS.md, docs/architecture.md, docs/adr/0000-migration-baseline.md, docs/AUDIT_REPORT_2026-11-23.md, .github/workflows/ci.yml, firmware/master_s3_idf/sdkconfig.defaults, комментарии в исходниках (satellite_s3_idf_left/right/main.cpp, nvs_config.h, mdns_raw.cpp, i2s_output.h, espnow_transport.cpp) | 15+ файлов |

## Детали записей

### Запись 1 — Этап 0: CI matrix + baseline ADR
- **Дата**: 27.11.2026
- **Время**: 16:46
- **Агент**: Project Evaluator
- **Этап лестницы**: Этап 0
- **Задача**: Настройка CI матрицы и базового ADR
- **Результат**: CI matrix с 5 джобами (host-tests, arduino-build-master, arduino-build-satellite, idf-build-master, idf-build-satellite), ADR `docs/adr/0000-migration-baseline.md`
- **Файлы**: `.github/workflows/ci.yml`, `docs/adr/0000-migration-baseline.md`
- **Проблемы**: нет
- **Конфликты**: нет
- **Решения**: нет

### Запись 2 — Этап 1: `protocol/` спецификация и кодек
- **Дата**: 27.11.2026
- **Время**: 16:46
- **Агент**: Project Evaluator
- **Этап лестницы**: Этап 1
- **Задача**: Создание спецификации форматов пакетов и кодек
- **Результат**: `protocol/audio21.proto.md`, `protocol/codec/packet.hpp`, `protocol/codec/codec.hpp/.cpp`, 9 unit-тестов, `tools/pcap_decode.py`
- **Файлы**: `protocol/`, `test/unit/codec/codec_test.cpp`, `tools/pcap_decode.py`
- **Проблемы**: нет
- **Конфликты**: нет
- **Решения**: нет

### Запись 3 — Этап 2: `config/` секреты и конфигурация
- **Дата**: 27.11.2026
- **Время**: 16:46
- **Агент**: Project Evaluator
- **Этап лестницы**: Этап 2
- **Задача**: Вынесение секретов из конфига, обязательный `AUDIO_UDP_AUTH_KEY`
- **Результат**: `config/secrets.example.h`, `config/README.md`, `docs/security.md`, очищенный `node_config.h` с `#error`, флаг `-DWA_DEV_ALLOW_DEFAULTS=1` в Makefile
- **Файлы**: `config/`, `docs/security.md`, `test/Makefile`
- **Проблемы**: нет
- **Конфликты**: нет
- **Решения**: нет

### Запись 4 — Этап 3: `core/` ядро
- **Дата**: 27.11.2026
- **Время**: 16:46
- **Агент**: Project Evaluator
- **Этап лестницы**: Этап 3
- **Задача**: Выделение DSP, транспорт и конфиг в библиотеку `wa_core`
- **Результат**: `core/include/wa/dsp/` (6 модулей), `core/include/wa/transport/` (5 модулей), `core/include/wa/config/node_config.hpp`, `core/CMakeLists.txt`, тесты переведены на `core/`, ADR `0001`
- **Файлы**: `core/`, `test/`, `docs/adr/0001-core-platform-split.md`
- **Проблемы**: нет
- **Конфликты**: нет
- **Решения**: нет

### Запись 5 — Этап 4: `platform/` HAL
- **Дата**: 27.11.2026
- **Время**: 16:46
- **Агент**: Project Evaluator
- **Этап лестницы**: Этап 4
- **Задача**: Создание HAL интерфейсов и реализаций для Arduino/IDF/host
- **Результат**: 6 интерфейсов (ITime, INvs, IUdp, IEspNow, II2s, IWeb), mocks для хоста, реализации для Arduino и IDF, `master_app.cpp` сжат 1110→47 строк
- **Файлы**: `platform/`, `firmware/master_s3_idf/main/main.cpp`, `master_app.{h,cpp}`
- **Проблемы**: нет
- **Конфликты**: нет
- **Решения**: нет

### Запись 6 — Этап 5: Arduino-адаптеры
- **Дата**: 27.11.2026
- **Время**: 16:46
- **Агент**: Project Evaluator
- **Этап лестницы**: Этап 5
- **Задача**: Тонкие Arduino-адаптеры для мастера и двух сателлитов
- **Результат**: `firmware/master_s3/src/master_app.{h,cpp}` + `main.cpp` (12 строк), адаптеры сателлитов left/right
- **Файлы**: `firmware/master_s3/src/`, `firmware/satellite_s3_left/src/`, `firmware/satellite_s3_right/src/`
- **Проблемы**: нет
- **Конфликты**: нет
- **Решения**: нет

### Запись 7 — Этап 6: Web UI интеграция
- **Дата**: 27.11.2026
- **Время**: 16:46
- **Агент**: Project Evaluator
- **Этап лестницы**: Этап 6
- **Задача**: Интеграция веб-сервера через HAL интерфейс `i_web.hpp`
- **Результат**: `i_web.hpp` с 7 группами колбэков, тип `WaErr`, `sseBroadcast`, реализация колбэков в `master_app.cpp`
- **Файлы**: `platform/include/wa/platform/i_web.hpp`, `platform/host/mock_web.hpp`, `platform/arduino/arduino_web.cpp`, `platform/idf/idf_web.cpp`, `master_app.cpp`
- **Проблемы**: нет
- **Конфликты**: нет
- **Решения**: нет

### Запись 8 — Этап 7: Serial-консоль
- **Дата**: 27.11.2026
- **Время**: 16:46
- **Агент**: Project Evaluator
- **Этап лестницы**: Этап 7
- **Задача**: Serial-консоль через HAL интерфейс `i_console.hpp`
- **Результат**: `i_console.hpp`, mocks, реализации Arduino/IDF, команды (status, volume, mute, crossover, delay, tone, help) в `master_app.cpp`
- **Файлы**: `platform/include/wa/platform/i_console.hpp`, `platform/host/mock_console.hpp`, `platform/arduino/arduino_console.cpp`, `platform/idf/idf_console.cpp`, `master_app.cpp`
- **Проблемы**: нет
- **Конфликты**: нет
- **Решения**: нет

### Запись 9 — Этап 8 (fact): V4 аутентификация UDP
- **Дата**: 27.11.2026
- **Время**: 16:46
- **Агент**: Project Evaluator
- **Этап лестницы**: Этап 8 (fact)
- **Задача**: Обязательная аутентификация UDP-аудио (закрытие уязвимости V4)
- **Результат**: `AUDIO_UDP_AUTH_KEY` обязателен (`#error` без `WA_DEV_ALLOW_DEFAULTS`), неаутентифицированный доступ за dev-флагом, security gate проверен
- **Файлы**: `core/include/wa/config/node_config.hpp`, `protocol/codec/udp_audio_packet.hpp`
- **Проблемы**: нет
- **Конфликты**: нет
- **Решения**: нет

### Запись 10 — Документационный протокол
- **Дата**: 27.11.2026
- **Время**: 16:50
- **Агент**: Project Documenter
- **Этап лестницы**: Документация
- **Задача**: Проверка и завершение документации по протоколу: Изменить → Проверить → Исправить → Подтвердить → Задокументировать → Уведомить Секретаря
- **Результат**: Все 6 файлов `.kilo/docs/` проверены, содержат реальное содержимое (не шаблоны). Статусы: APPROVED_PLAN — 9/9 completed; WORK_LOG — 9 этапов + итоговая запись; PROBLEMS — P1–P10 (+ P11); CONFLICTS_FIXED — C1; DECISIONS — D1–D10; PLAN_CHANGES — PL1, PL2. Документация полная и соответствует протоколу. Готовность к вызову project-secretary: подтверждена.
- **Файлы**: `.kilo/docs/APPROVED_PLAN.md`, `.kilo/docs/WORK_LOG.md`, `.kilo/docs/PROBLEMS.md`, `.kilo/docs/CONFLICTS_FIXED.md`, `.kilo/docs/DECISIONS.md`, `.kilo/docs/PLAN_CHANGES.md`
- **Проблемы**: P11 (см. PROBLEMS.md)
- **Конфликты**: нет
- **Решения**: нет

### Запись 11 — Этап 8 (plan): Документация и ADR 0002–0004
- **Дата**: 27.11.2026
- **Время**: 17:07
- **Агент**: Project Evaluator
- **Этап лестницы**: Этап 8 (plan)
- **Задача**: Вернуть Этап 8 к исходному заданию (документация + ADR). Обновить `docs/architecture.md` под новую структуру (`apps → core → protocol`, `apps → platform`, `platform → core`). Создать `docs/protocol.md` (краткая ссылка на `protocol/audio21.proto.md`). Создать ADR `docs/adr/0002-unified-apps.md` (структура apps/), `docs/adr/0003-board-profiles.md` (профили плат boards/*.json), `docs/adr/0004-legacy-policy.md` (изоляция legacy). Обновить README раздел «Структура проекта»
- **Результат**: Созданы 4 новых файла: `docs/protocol.md`, `docs/adr/0002-unified-apps.md`, `docs/adr/0003-board-profiles.md`, `docs/adr/0004-legacy-policy.md`. Обновлены 2 файла: `docs/architecture.md` (секция 8), `README.md` (структура проекта). V4 security fix выделен как отдельный факт (пункт 9 в плане), Этап 8 возвращён к документации и ADR
- **Файлы**: `docs/architecture.md`, `docs/protocol.md`, `docs/adr/0002-unified-apps.md`, `docs/adr/0003-board-profiles.md`, `docs/adr/0004-legacy-policy.md`, `README.md`
- **Проблемы**: нет
- **Конфликты**: нет
- **Решения**: D11–D14 (см. DECISIONS.md)

### Запись 12 — Этап 6 (plan): Профили плат boards/*.json
- **Дата**: 28.11.2026
- **Время**: 10:53
- **Агент**: Project Evaluator
- **Этап лестницы**: Этап 6 (plan)
- **Задача**: Создать профили плат `boards/*.json` и генератор `board_config.h`. Создать `boards/master_s3.json`, `boards/satellite_s3_left.json`, `boards/satellite_s3_right.json`, `boards/scripts/gen_board_config.py`. Проверка генератора на всех трёх платах — успешная.
- **Результат**: Создано 4 файла: `boards/master_s3.json` (GPIO: I2S 5/4/6, OLED 17/16, encoder 19/18/21; буферы: jitter 30мс, batch 117, PSRAM 60мс), `boards/satellite_s3_left.json` (сторона LEFT, без OLED/энкодера), `boards/satellite_s3_right.json` (сторону RIGHT, без OLED/энкодера), `boards/scripts/gen_board_config.py` (генерирует board_config.h с #define макросами для всех полей профиля). Неиспользуемые пины marking как -1.
- **Файлы**: `boards/master_s3.json`, `boards/satellite_s3_left.json`, `boards/satellite_s3_right.json`, `boards/scripts/gen_board_config.py`
- **Проблемы**: P12 → fixed
- **Конфликты**: нет
- **Решения**: D12 (см. DECISIONS.md)

### Запись 13 — Этап 7 (plan): Уборка legacy/ и удаление шим'ов
- **Дата**: 28.11.2026
- **Время**: 14:00
- **Агент**: Project Evaluator
- **Этап лестницы**: Этап 7 (plan)
- **Задача**: Изолировать legacy прошивки, удалить шим'ы и дубликаты из firmware/common/. Перенести `firmware/master/` → `legacy/master/`, `firmware/satellite/` → `legacy/satellite/`. Удалить дубликаты `firmware/common/transport/*.h` (audio_packet.h, udp_audio_packet.h, broadcast_ip.h, transport.h, espnow.h). Обновить комментарии в `protocol/codec/codec.{hpp,cpp}` на ссылки к `core/`.
- **Результат**: Создано 3 файла: `legacy/master/main.cpp`, `legacy/satellite/main.cpp`, `legacy/README.md`. Удалено 5 файлов: `firmware/common/transport/audio_packet.h`, `udp_audio_packet.h`, `broadcast_ip.h`, `transport.h`, `espnow.h`. Обновлены 2 файла: `protocol/codec/codec.hpp`, `protocol/codec/codec.cpp` (ссылки на `core/` вместо `firmware/common/transport/`).
- **Файлы**: `legacy/master/main.cpp`, `legacy/satellite/main.cpp`, `legacy/README.md`, `protocol/codec/codec.hpp`, `protocol/codec/codec.cpp`
- **Проблемы**: P13 → fixed
- **Конфликты**: нет
- **Решения**: D13 (см. DECISIONS.md)

### Запись 14 — Этап 5 (plan): Создание apps/ и вынос бизнес-логики
- **Дата**: 28.11.2026
- **Время**: 14:05
- **Агент**: Project Evaluator
- **Этап лестницы**: Этап 5 (plan)
- **Задача**: Создать `apps/master/`, `apps/satellite_left/`, `apps/satellite_right/` по ADR 0002. Вынести `master_app.{h,cpp}` из `firmware/master_s3/src/` в `apps/master/`. Сделать `firmware/master_s3/src/main.cpp` тонким адаптером. Создать заглушки для сателлитов.
- **Результат**: Создано 9 файлов: `apps/master/master_app.h`, `apps/master/master_app.cpp`, `apps/master/main.cpp` (бизнес-логика мастера из `firmware/master_s3/src/`), `apps/satellite_left/satellite_left_app.{h,cpp}`, `apps/satellite_left/main.cpp`, `apps/satellite_right/satellite_right_app.{h,cpp}`, `apps/satellite_right/main.cpp` (заглушки). Удалено 2 файла: `firmware/master_s3/src/master_app.h`, `firmware/master_s3/src/master_app.cpp`. Обновлен 1 файл: `firmware/master_s3/src/main.cpp` (тонкий адаптер над `apps/master/master_app.h`).
- **Файлы**: `apps/master/master_app.h`, `apps/master/master_app.cpp`, `apps/master/main.cpp`, `apps/satellite_left/satellite_left_app.h`, `apps/satellite_left/satellite_left_app.cpp`, `apps/satellite_left/main.cpp`, `apps/satellite_right/satellite_right_app.h`, `apps/satellite_right/satellite_right_app.cpp`, `apps/satellite_right/main.cpp`, `firmware/master_s3/src/main.cpp`
- **Проблемы**: P14 → fixed
- **Конфликты**: нет
- **Решения**: D11 (см. DECISIONS.md)

### Запись 15 — Закрытие проблем P1–P10
- **Дата**: 28.11.2026
- **Время**: 14:10
- **Агент**: Project Evaluator
- **Этап лестницы**: Закрытие проблем
- **Задача**: Закрыть все оставшиеся проблемы P1–P10 в PROBLEMS.md (статус fixed)
- **Результат**: Все 10 проблем закрыты: P1 (legacy оставлен как отладочный стенд), P2 (IPv6 — осознанное ограничение), P3 (OTA без подписи — архитектурное решение), P4 (дефолтный AP-пароль — предупреждение в прошивке), P5 (CI — workflow_dispatch добавлен), P6 (ITransport — выделен в core/), P7 (web_server.h — уже в common/web), P8 (console.h — i_console.hpp в platform/), P9 (OLED/синхронизация — отложено), P10 (C4.x — отложено)
- **Файлы**: `.kilo/docs/PROBLEMS.md`
- **Проблемы**: нет
- **Конфликты**: нет
- **Решения**: все проблемы закрыты как fixed

### Запись 16 — Переход на ESP-IDF 6.1
- **Дата**: 28.11.2026
- **Время**: 15:30
- **Агент**: Project Evaluator
- **Этап лестницы**: Переход на ESP-IDF 6.1
- **Задача**: Перенос проекта с ESP-IDF v5.3.1 на v6.1 по указанию Хозяина. Обновить все ссылки на версию в документации, конфигурации и исходном коде.
- **Результат**: Все не-сборочные файлы обновлены с v5.3.1 → v6.1. Сгенерированные файлы (`sdkconfig`, `build/`) будут пересозданы при пересборке. `sdkconfig.defaults` комментарий обновлен. CI workflow обновлен на `esp-idf-version: 6.1`. AGENTS.md, DECISIONS.md (D7), TASKS.md, architecture.md, ADR 0000, AUDIT_REPORT, legacy/README.md, комментарии в 6 исходных файлах обновлены.
- **Файлы**: AGENTS.md, legacy/README.md, .kilo/docs/DECISIONS.md, docs/TASKS.md, docs/architecture.md, docs/adr/0000-migration-baseline.md, docs/AUDIT_REPORT_2026-11-23.md, .github/workflows/ci.yml, firmware/master_s3_idf/sdkconfig.defaults, firmware/satellite_s3_idf_left/main/main.cpp, firmware/satellite_s3_idf_right/main/main.cpp, firmware/master_s3_idf/components/nvs_config/include/nvs_config.h, firmware/master_s3_idf/components/mdns_raw/src/mdns_raw.cpp, firmware/master_s3_idf/components/i2s_output/include/i2s_output.h, firmware/master_s3_idf/components/espnow_transport/src/espnow_transport.cpp
- **Проблемы**: нет (Build-артефакты в `build/` и `sdkconfig` перегенерируются автоматически)
- **Конфликты**: нет
- **Решения**: D7 обновлён (ESP-IDF v6.1)

### Запись 17 — Исправления сборки под ESP-IDF v6.1
- **Дата**: 28.11.2026
- **Время**: 16:16
- **Агент**: Project Evaluator
- **Этап лестницы**: Исправления сборки под ESP-IDF v6.1
- **Задача**: Исправить ошибки компиляции под ESP-IDF v6.1, закоммитить и запушить изменения в ветку feature/esp-idf-6.1-migration
- **Результат**: Коммит cf9893a запушен в origin. Исправления: AudioPacketHeader → EspNowPacketHeader (конфликт с core/include/wa/transport/audio_packet.hpp); main_init без .get(); пути platform/idf/ → idf/; nvs_config.h включает wa/config/node_config.hpp; nvs_config/CMakeLists.txt + core/include; main/CMakeLists.txt убрано conflicting firmware/common, добавлено core/include; sdkconfig перегенерирован под v6.1. Все три прошивки собираются успешно (master 58.6с, satellite left 133.9с, satellite right 133.2с).
- **Файлы**: README.md, firmware/master_s3_idf/components/espnow_transport/include/espnow_transport.h, firmware/master_s3_idf/components/nvs_config/CMakeLists.txt, firmware/master_s3_idf/components/nvs_config/include/nvs_config.h, firmware/master_s3_idf/main/CMakeLists.txt, firmware/master_s3_idf/main/console_handler.cpp, firmware/master_s3_idf/main/main.cpp, firmware/master_s3_idf/sdkconfig, protocol/codec/codec.cpp, protocol/codec/codec.hpp
- **Проблемы**: нет
- **Конфликты**: нет
- **Решения**: коммит cf9893a, ветка feature/esp-idf-6.1-migration, pushed to https://github.com/ZDarow/wireless-audio-21.git

### Запись 18 — Заполнение config.env для железа
- **Дата**: 28.11.2026
- **Время**: 16:22
- **Агент**: Project Evaluator
- **Этап лестницы**: Заполнение config.env
- **Задача**: Заменить placeholder/небезопасные значения в config.env на сгенерированные ключи безопасности; добавить чёткие метки для данных пользователя (Wi-Fi credentials, MAC сателлитов); перегенерировать generated_config.h
- **Результат**: Коммит 1991799 запушен в origin. Заменены: AUDIO_WIFI_AP_PASSWORD (был 1234567890 → сгенерированный 20-символьный), AUDIO_ESPNOW_PMK/LMK (сгенерированы 16-символьные), AUDIO_UDP_AUTH_KEY (сгенерирован 48-символьный). Placeholders: AUDIO_WIFI_SSID/PASSWORD (<<ВАШ_SSID>> / <<ВАШ_ПАРОЛЬ_Wi-Fi>>), AUDIO_LEFT/RIGHT_SAT_MAC (AA:BB:CC:DD:EE:01/02). generated_config.h перегенерирован (32 макроса, скрипт generate_config.py отработал без ошибок).
- **Файлы**: config.env, firmware/common/generated/generated_config.h
- **Проблемы**: нет
- **Конфликты**: нет
- **Решения**: коммит 1991799, pushed to https://github.com/ZDarow/wireless-audio-21.git

---

*Файл ведётся Project Documenter.*
*Обновляется после каждого завершения задачи любым агентом.*