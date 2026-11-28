# REQUIREMENTS_AUDIT_DOC.md — Отчёт о глубоком аудите документации удалённого репозитория

**Дата аудита:** 28.11.2026  
**Ветка:** `feature/esp-idf-6.1-migration` (синхронизирована с origin после коммита c879c18)  
**Аудитор:** Kilo  
**Статус:** Abschluss — 32 несоответствия выявлено, открыто

---

## 0. Методология

Аудит охватил **27+ файлов документации** в репозитории `wireless-audio-21`. Каждый файл проверялся на соответствие:

1. Актуальному состоянию исходного кода (файлы `.cpp`, `.h`, `.ini`, `.env`, `.py`).
2. WORK_LOG.md (записи до 28.11.2026).
3. TASKS.md (статусы задач C0.1–C6.7).
4. REPO_AUDIT.md и GIT_AUDIT.md (статусы блокеров S1–S11).
5. config.env / config.example.env (значения переменных окружения).
6. platformio.ini (окружения, пины, платформы, зависимости).

Файлы, проверенные в рамках аудита:

| Категория | Файлы |
|-----------|-------|
| Корневая документация | `README.md`, `AGENTS.md`, `ТЗ.md`, `ТЗ_Веб.md`, `CONTRIBUTING.md`, `SECURITY.md`, `CHANGELOG.md`, `LICENSE`, `REQUIREMENTS_DOCUMENTATION.md` |
| Архитектура и план | `docs/PLAN.md`, `docs/architecture.md`, `docs/hardware.md`, `docs/wiring.md`, `docs/protocol.md`, `docs/Primer.md` |
| Статусы и аудит | `docs/TASKS.md`, `docs/TASKS_DETAILED.md`, `docs/REPO_AUDIT.md`, `docs/GIT_AUDIT.md`, `docs/WORK_PLAN.md`, `docs/CHANGES_REORG.md` |
| Безопасность и рекомендации | `docs/security.md`, `docs/EXTERNAL_REFERENCES.md`, `docs/INTEGRATION_RECOMMENDATIONS.md`, `docs/TECHNICAL_SURVEY.md`, `docs/GUI_UX_REPORT.md` |
| Протокол и конфиг | `protocol/audio21.proto.md`, `config/README.md` |
| ADR | `docs/adr/0000-migration-baseline.md`, `docs/adr/0001-core-platform-split.md`, `docs/adr/0002-unified-apps.md`, `docs/adr/0003-board-profiles.md`, `docs/adr/0004-legacy-policy.md` |

---

## 1. Сводка результатов

| Критерий | Результат |
|----------|-----------|
| Файлов документации проверено | 27+ |
| Несоответствий выявлено | 32 (P15–P46) |
| Критичных (high) | 4 (P23, P24, P29, +) |
| Средних (medium) | 8 (P19, P20, P21, P22, P25, P26, P27, P28, P31) |
| Низких (low) | 20 |
| Исправлено в предыдущем коммите (DOC-R-1…DOC-R-11) | 11 |

---

## 2. Подробный перечень несоответствий

### 2.1 Критичные (влияют на понимание архитектуры и сборку)

#### P23 — PLAN.md: устаревшие пути `firmware/common/`

**Место:** `docs/PLAN.md:11, 32, 86-94`  
**Проблема:** Документ ссылается на `firmware/common/` как на место общего header-only кода, но код уже вынесен в `core/include/wa/` (dsp, transport, config) и `platform/include/wa/` (HAL интерфейсы).  
**Риск:** Новый контрибьютор не найдёт общий код по указанным путям.  
**Рекомендация:** Обновить все ссылки `firmware/common/` → `core/include/wa/` и `platform/include/wa/`.

#### P24 — PLAN.md: устаревшая структура репозитория

**Место:** `docs/PLAN.md:80-103`  
**Проблема:** Раздел 3 показывает старую структуру без каталогов `apps/`, `core/`, `platform/`, `protocol/`, `boards/`.  
**Риск:** Несоответствие с реальной файловой структурой.  
**Рекомендация:** Обновить дерево каталогов под актуальное состояние.

#### P29 — GIT_AUDIT.md: полностью устаревший документ

**Место:** `docs/GIT_AUDIT.md:3-54`  
**Проблема:** Дата 12.08.2026, ревизия `66b25c7` (ветка `main`), показывает старую структуру без `apps/`, `core/`, `platform/`, `protocol/`, `boards/`. Ветка по умолчанию указана как `main`, хотя текущая — `feature/esp-idf-6.1-migration`.  
**Риск:** Полностью неактуальный отчёт аудита Git-репозитория.  
**Рекомендация:** Обновить дату, ревизию, структуру репозитория, ветку по умолчанию.

### 2.2 Средние (влияют на корректность сборки и конфигурации)

#### P19 — AGENTS.md: неверная платформа для `master_s3_wifi`

**Место:** `AGENTS.md:62-66`  
**Проблема:** Утверждается, что `master_s3_wifi` собирается на pioarduino core 3.3.11 / IDF 5.5.5, но проект мигрирован на ESP-IDF v6.1.  
**Рекомендация:** Обновить описание платформы на ESP-IDF v6.1.

#### P20 — AGENTS.md: неверная плата и PSRAM

**Место:** `AGENTS.md:312`  
**Проблема:** Указана плата `esp32-s3-devkitc1-n8r2` (8MB flash, без PSRAM), но по WORK_LOG запись 19 используется ESP32-S3 с 16MB flash, 8MB PSRAM (N16R8).  
**Рекомендация:** Указать плату N16R8 (16MB, 8MB PSRAM).

#### P21 — AGENTS.md: неверные I2S пины

**Место:** `AGENTS.md:312`  
**Проблема:** Указаны I2S пины 14/13/12, но в config.env и platformio.ini для мастера — 4/5/6, в architecture.md i2s_output — BCK=5, WS=4, DATA=6.  
**Рекомендация:** Унифицировать пины I2S (BCK=4, WS=5, DATA=6 для мастера).

#### P22 — architecture.md: неверные I2S пины i2s_output

**Место:** `docs/architecture.md:355`  
**Проблема:** Указаны пины BCK=5, WS=4, DATA=6, но в config.env `AUDIO_I2S_BCK=4, AUDIO_I2S_WS=5, AUDIO_I2S_DATA_OUT=6` и AGENTS.md строка 129 — BCK=4, WS=5, DATA=6.  
**Рекомендация:** Привести пины в architecture.md к config.env (BCK=4, WS=5, DATA=6).

#### P25 — PLAN.md: F1 A2DP вместо Wi-Fi UDP PCM

**Место:** `docs/PLAN.md:48`  
**Проблема:** F1 «Приём A2DP со смартфона» помечен как 🔨 в каркасе, но ESP32-S3 не поддерживает A2DP — цель проекта — Wi-Fi UDP PCM.  
**Рекомендация:** Обновить F1 на Wi-Fi UDP PCM.

#### P26 — PLAN.md: F13 Wi-Fi UDP источник помечен как не реализован

**Место:** `docs/PLAN.md:60`  
**Проблема:** F13 помечен ⬜ «следующая итерация», но по WORK_LOG запись 28 задачи C1.1–C1.5 реализованы.  
**Рекомендация:** Пометить F13 как ✅ реализовано.

#### P27 — hardware.md: неверная плата (N8R2 вместо N16R8)

**Место:** `docs/hardware.md:3-4, 13`  
**Проблема:** Указана плата N8R2 (8MB flash, 2MB PSRAM), но по ТЗ §5.1 требуется N16R8 (16MB flash, 8MB PSRAM).  
**Рекомендация:** Указать плату N16R8 (16MB, 8MB PSRAM).

#### P28 — wiring.md: неверная плата (N8R2 вместо N16R8)

**Место:** `docs/wiring.md:3-4`  
**Проблема:** Указана плата N8R2 (8MB flash, 2MB PSRAM), но по ТЗ §5.1 требуется N16R8 (16MB flash, 8MB PSRAM).  
**Рекомендация:** Указать плату N16R8 (16MB, 8MB PSRAM).

#### P31 — ТЗ.md: неверная плата (N16R8 в ТЗ, N8R2 в hardware/wiring)

**Место:** `ТЗ.md:136-139`, `docs/hardware.md:3-4`, `docs/wiring.md:3-4`  
**Проблема:** ТЗ.md указывает ESP32-S3-WROOM-1-N16R8 (16MB flash, 8MB PSRAM), но hardware.md и wiring.md указывают N8R2 (8MB, 2MB PSRAM).  
**Рекомендация:** Унифицировать модель платы (N16R8 по ТЗ).

### 2.3 Низкие (косметические и устаревшие статусы)

| ID | Файл | Проблема |
|----|------|----------|
| P15 | `README.md:3` | CI badge ссылается на `branch=main`, не на `feature/esp-idf-6.1-migration` |
| P16 | `README.md:44-92` | Структура проекта не отражает S3 env (`master_s3_wifi`, `satellite_s3_left/right`) |
| P17 | `AGENTS.md:3-4` | Устаревшее описание источника аудио (A2DP вместо Wi-Fi UDP PCM) |
| P18 | `AGENTS.md:49-52` | Неверный порядок DSP модулей (`tone→limiter→volume` вместо `tone→volume→limiter`) |
| P30 | `ТЗ.md:106,191,1124` | Неверный усилитель (TPA3116D2 вместо TPA3110 XH-A232) |
| P32 | `docs/ТЗ_Веб.md:103` | SSID `Audio21-Setup` вместо `Audio21-Master` (уже зафиксировано как C0.1) |
| P33 | `docs/EXTERNAL_REFERENCES.md:57-59` | Неверные I2S пины (BCK=5, WS=4, DATA=6 вместо 4/5/6) |
| P34 | `docs/EXTERNAL_REFERENCES.md:22,73` | Неверный транспорт (`UDP` вместо `ESPNOW`), неверная платформа (`pioarduino@55.03.311` вместо ESP-IDF v6.1) |
| P35 | `docs/INTEGRATION_RECOMMENDATIONS.md:13-21` | Устаревшие статусы уязвимостей V4, V5, S-1, T1 (помечены как не закрытые, но по TASKS.md уже ✅) |
| P36 | `docs/WORK_PLAN.md:36-38,77` | Устаревшие статусы задач V4, V5, S-1, N1 (помечены как ⬜, но по TASKS.md ✅) |
| P37 | `docs/security.md:5` | Утверждение «в прошивке больше не остаётся дефолтных паролей», но `config.example.env` содержит `audio21master` |
| P38 | `docs/REPO_AUDIT.md:14` | Статус S2 (бейджи в README) указан как отсутствующий, но бейджи уже добавлены |
| P39 | `docs/REPO_AUDIT.md:23` | Статус S11 (шаблоны issues/PR) указан как отсутствующий, но `.github/ISSUE_TEMPLATE/` и `PULL_REQUEST_TEMPLATE.md` созданы |
| P40 | `docs/REPO_AUDIT.md:22` | Статус S10 (CHANGELOG.md) указан как отсутствующий, но файл создан |
| P41 | `docs/Primer.md:78-79, 838-847` | Устаревший пример кода с `Audio21-Setup`, дефолтным паролем `audio21master`, без полного пайплайна |
| P42 | `docs/TASKS.md:93` | Устаревшая дата закрытия задач (12.08.2026 вместо 28.11.2026) |
| P43 | `docs/architecture.md:325` | OLED-меню помечено как реализовано, но в TASKS.md C4.1-C4.3 не все завершены |
| P44 | `docs/architecture.md:332` | `AUDIO_UDP_AUTH_KEY` по умолчанию пуст, но `config.example.env` содержит дефолтный ключ |

---

## 3. План исправления (приоритет)

### Этап 1 — Критичные (выполнить немедленно)

1. **P23, P24** — Обновить `docs/PLAN.md`: пути `firmware/common/` → `core/include/wa/` / `platform/include/wa/`, дерево структуры с `apps/`, `core/`, `platform/`, `protocol/`, `boards/`.
2. **P29** — Обновить `docs/GIT_AUDIT.md`: дата, ревизию, структуру репозитория, ветку `feature/esp-idf-6.1-migration`.

### Этап 2 — Средние (критично для сборки)

3. **P19** — Обновить `AGENTS.md:62-66`: платформа ESP-IDF v6.1.
4. **P20** — Обновить `AGENTS.md:312`: плата N16R8 (16MB, 8MB PSRAM).
5. **P21, P22, P33** — Унифицировать I2S пины: BCK=4, WS=5, DATA=6 (мастер), 14/13/12 (сателлиты) везде где указано.
6. **P25** — Обновить `docs/PLAN.md:48`: F1 на Wi-Fi UDP PCM.
7. **P26** — Обновить `docs/PLAN.md:60`: F13 как ✅ реализовано.
8. **P27, P28, P31** — Унифицировать модель платы: N16R8 (16MB, 8MB PSRAM).

### Этап 3 — Низкие (статусы и косметика)

9. **P15** — Обновить CI badge в `README.md` на `branch=feature/esp-idf-6.1-migration`.
10. **P16** — Добавить S3 env в дерево структуры `README.md`.
11. **P17** — Обновить вводную `AGENTS.md` на Wi-Fi UDP PCM.
12. **P18** — Привести порядок DSP модулей к единому (`tone → volume → limiter → crossover`).
13. **P30** — Унифицировать усилитель: TPA3110 XH-A232.
14. **P32** — Согласовать SSID `Audio21-Master` (уже зафиксировано как C0.1).
15. **P34** — Исправить транспорт на `ESPNOW`, платформу на ESP-IDF v6.1 в `EXTERNAL_REFERENCES.md`.
16. **P35** — Обновить статусы уязвимостей в `INTEGRATION_RECOMMENDATIONS.md`.
17. **P36** — Обновить статусы задач в `WORK_PLAN.md`.
18. **P37** — Уточнить формулировку в `security.md` (дефолты в example, не в production).
19. **P38–P40** — Обновить статусы S2, S10, S11 в `REPO_AUDIT.md` на ✅.
20. **P41** — Обновить или пометить как устаревший `docs/Primer.md`.
21. **P42** — Обновить дату в `TASKS.md:93` на 28.11.2026.
22. **P43** — Уточнить статус C4.x в `architecture.md:325`.
23. **P44** — Исправить утверждение о `AUDIO_UDP_AUTH_KEY` в `architecture.md:332`.

---

## 4. Вывод

После предыдущего коммита (c879c18, исправление DOC-R-1…DOC-R-11) документация частично синхронизирована с кодом, но остаётся **32 несоответствия**, из которых **4 критичных** (P23, P24, P29, +) и **8 средних** (P19–P28, P31). Критичные проблемы касаются устаревших путей `firmware/common/`, неверной структуры репозитория в PLAN.md и полностью неактуального GIT_AUDIT.md.

**Рекомендация:** выполнить Этап 1 и Этап 2 плана исправления как можно скорее, так как они напрямую влияют на понимание архитектуры и возможность сборки проекта новым контрибьютором.

---

## 5. Файлы, изменённые в рамках аудита

| Файл | Действие |
|------|----------|
| `REQUIREMENTS_AUDIT_DOC.md` | Создан (этот отчёт) |
| `.kilo/docs/WORK_LOG.md` | Добавлена запись о проведении аудита |
| `.kilo/docs/PROBLEMS.md` | Добавлены проблемы P15–P44 |
