# ADR 0000 — Миграционный baseline (Этап 0)

**Статус:** Принят  
**Этап:** 0 — Подготовка CI и инвентаризация  
**Связанный PR:** Этап 0 (CI-матрица + baseline)  
**Дата:** 27.11.2026

## 1. Цель

Зафиксировать текущее состояние репозитория `wireless-audio-21` до начала инкрементальной миграции к целевой архитектуре (`core/` + `platform/` + `protocol/`). Baseline необходим для:

- проверяемости миграции (каждый этап оставляет `main` зелёным),
- сравнения до/после (ABI/API, покрытие тестами, структура зависимостей),
- определения модулей, которые нельзя протестировать на хосте без Arduino/IDF.

---

## 2. Текущий список файлов `firmware/common/`

Все модули header-only (кроме `.cpp` в `web/`), подключаются через `-I firmware/common/<подкаталог>`.

### `firmware/common/audio/` (DSP-конвейер)

| Файл | Назначение |
|---|---|
| `crossover.h` | Linkwitz-Riley 4-го порядка (LPF/HPF) |
| `delay_line.h` | Кольцевой буфер задержки 0..200 мс |
| `drift_correction.h` | Медианный фильтр 8 отсчётов, подстройка джиттер-буфера (C3.4) |
| `jitter_buffer.h` | FIFO с целевым уровнем наполнения |
| `pcm_pipeline.h` | Полный конвейер мастера: tone → volume → limiter → crossover |
| `udp_audio_receiver.h` | Приём UDP PCM со смартфона (магия 0xA210/0xA211, HMAC) |
| `volume_control.h` | Громкость 0..100, mute, плавный фейд |
| `i2s_output.h` | Вывод на ЦАП через I2S |

### `firmware/common/transport/` (транспорт пакетов)

| Файл | Назначение |
|---|---|
| `audio_packet.h` | Формат аудио-пакета мастер→сателлит (16-байт заголовок) |
| `broadcast_ip.h` | Вычисление broadcast-адреса |
| `espnow.h` | ESP-NOW транспорт (unicast/broadcast) |
| `transport.h` | |
| `udp_audio_packet.h` | Формат UDP-пакета смартфон→мастер (18-байт заголовок + HMAC) |
| `udp_transport.h` | UDP транспорт (discovery, аудио unicast) |

### `firmware/common/config/` (конфигурация)

| Файл | Назначение |
|---|---|
| `node_config.h` | Struktury настроек (`NodeConfig`, дефолты из макросов) |
| `storage.h` | NVS хранение (миграции v1→v4) |

### `firmware/common/web/` (Web UI + REST API)

| Файл | Назначение |
|---|---|
| `auth.h` | Аутентификация (PBKDF2-HMAC-SHA256, SHA-256, CSRF, сессии) |
| `internet_check.h` | Проверка интернет-соединения |
| `logs.h` | Логирование |
| `web_server.h` | HTTP REST API + SSE (WebServer, ArduinoJson) |
| `web_spa.h` | HTML SPA панели управления |
| `wifi_store.h` | Хранение Wi-Fi профилей (Preferences) |
| `web_api.cpp` | Реализация REST API |
| `web_auth.cpp` | Реализация аутентификации |
| `web_server.cpp` | Реализация веб-сервера |
| `web_sse.cpp` | Реализация SSE |

### `firmware/common/ui/` (OLED + энкодер)

| Файл | Назначение |
|---|---|
| `display.h` | OLED-меню (SSD1306, I2C) |
| `encoder.h` | Энкодер KY-040 |

### `firmware/common/util/` (утилиты)

| Файл | Назначение |
|---|---|
| `logger.h` | Логгер |
| `timing.h` | Вспомогательные функции времени |

### `firmware/common/generated/` (генерируется, не коммитится)

| Файл | Назначение |
|---|---|
| `generated_config.h` | Генерируется `scripts/generate_config.py` из `config.env` (23 макроса) |

---

## 3. Карта зависимостей (`#include`)

Ниже приведён предварительный граф зависимостей, составленный вручную.  
Точный граф должен быть сгенерирован на Этапе 0 через `gcc -M` / `include-what-you-use` и сохранён как artifact.

```
audio/pcm_pipeline.h
  └── audio/volume_control.h
  └── audio/crossover.h

audio/drift_correction.h
  └── audio/jitter_buffer.h

audio/udp_audio_receiver.h
  └── transport/audio_packet.h

audio/i2s_output.h
  └── Arduino.h / esp_driver_i2s (ESP-IDF)

transport/audio_packet.h
  └── Arduino.h
  └── stdint.h

transport/udp_audio_packet.h
  └── transport/audio_packet.h (предположительно)

transport/espnow.h
  └── Arduino.h / esp_now.h (ESP-IDF)

transport/udp_transport.h
  └── Arduino.h / WiFiUDP

config/node_config.h
  └── firmware/common/generated/generated_config.h (генерируется)

config/storage.h
  └── nvs_flash/nvs.h (ESP-IDF)

web/auth.h
  └── (чистый C++, нет зависимостей от Arduino/IDF)

web/web_server.h
  └── WebServer.h (Arduino)
  └── ArduinoJson
  └── web/auth.h
  └── web/wifi_store.h

web/wifi_store.h
  └── Preferences.h (Arduino)

web/web_api.cpp, web_auth.cpp, web_server.cpp, web_sse.cpp
  └── web/web_server.h

web/logs.h, web/internet_check.h, web/web_spa.h
  └── WebServer.h / Arduino (предположительно)

ui/display.h
  └── Arduino.h, Wire.h, U8g2

ui/encoder.h
  └── Arduino.h

util/logger.h
  └── (зависимости уточняются)

util/timing.h
  └── (зависимости уточняются)
```

### Границы `core/` (после Этапа 3)

Модули **без** зависимостей от Arduino/IDF — кандидаты в `core/`:
- `audio/crossover.h`, `audio/delay_line.h`, `audio/jitter_buffer.h`,
  `audio/drift_correction.h`, `audio/pcm_pipeline.h`, `audio/volume_control.h`
- `transport/audio_packet.h`, `transport/broadcast_ip.h`,
  `transport/udp_audio_packet.h` (без Arduino-specific частей)
- `config/node_config.h` (без дефолтных секретов, без NVS)
- `web/auth.h` (чистый C++)

Модули **с** зависимостями от Arduino/IDF — остаются в `firmware/` / переезжают в `platform/`:
- `audio/udp_audio_receiver.h` (Wi-Fi/UDP)
- `audio/i2s_output.h` (I2S)
- `transport/espnow.h`, `transport/udp_transport.h` (ESP-NOW/UDP)
- `config/storage.h` (NVS)
- `web/*` (WebServer, ArduinoJson, Preferences)
- `ui/*` (OLED, энкодер)

---

## 4. Покрытие host-тестами (test/)

Тесты собираются на хосте через `test/Makefile` (g++, без Arduino/IDF):

```
TESTS = audio_filter_test transport_packet_test util_test udp_audio_receiver_test \
        auth_test drift_correction_test pcm_pipeline_test
```

### Покрыты хост-тестами

| Тест | Покрываемые модули |
|---|---|
| `audio_filter_test` | `audio/volume_control.h`, `audio/crossover.h`, `audio/pcm_pipeline.h` |
| `transport_packet_test` | `transport/audio_packet.h`, `transport/broadcast_ip.h`, `transport/udp_audio_packet.h` |
| `util_test` | `util/` (clamp, lerp, ring_buffer и др.) |
| `udp_audio_receiver_test` | `audio/udp_audio_receiver.h` (через Arduino-заглушки `test/stubs/`) |
| `auth_test` | `web/auth.h` (RFC 4231, RFC 7914, PBKDF2, CSRF, legacy-формат) |
| `drift_correction_test` | `audio/drift_correction.h` |
| `pcm_pipeline_test` | `audio/pcm_pipeline.h` |
| `config_gen_test.py` | `scripts/generate_config.py` (генерация `generated_config.h`) |

### Не покрыты хост-тестами (зависят от Arduino/IDF)

| Модуль | Причина |
|---|---|
| `audio/i2s_output.h` | I2S драйвер (esp_driver_i2s / Arduino I2S) |
| `transport/espnow.h` | ESP-NOW (esp_now.h, FreeRTOS) |
| `transport/udp_transport.h` | WiFiUDP (Arduino Wi-Fi стек) |
| `config/storage.h` | NVS (nvs_flash, ESP-IDF) |
| `web/web_server.h` + `.cpp` | WebServer, ArduinoJson, HTTP (Arduino) |
| `web/wifi_store.h` | Preferences (Arduino NVS-обёртка) |
| `web/logs.h`, `web/internet_check.h`, `web/web_spa.h` | Зависят от WebServer/Arduino |
| `ui/display.h` | OLED SSD1306, I2C (Arduino Wire, U8g2) |
| `ui/encoder.h` | Энкодер KY-040 (Arduino GPIO) |
| `console.h` | Serial-консоль (Arduino Serial) |

---

## 5. Инструменты и окружения

| Компонент | Версия | Путь |
|---|---|---|
| ESP-IDF (IDF-проекты) | v5.3.1 | `/home/mi/esp/esp-idf-v5.3.1/` |
| PlatformIO (Arduino-проекты) | pioarduino 55.03.311 (Arduino core 3.3.11 / IDF 5.5.5) | `platformio.ini` |
| Legacy PlatformIO | espressif32@6.9.0 (Arduino core 2.0.17) | `platformio.ini` (legacy env, не в CI) |

### Сборка прошивок (три проекта + legacy)

| Проект | Тип | Команда сборки |
|---|---|---|
| `firmware/master_s3_idf/` | ESP-IDF | `idf.py build` |
| `firmware/satellite_s3_idf_left/` | ESP-IDF | `idf.py build` |
| `firmware/satellite_s3_idf_right/` | ESP-IDF | `idf.py build` |
| `platformio.ini` (env `master_s3_wifi`, `satellite_s3_left`, `satellite_s3_right`) | Arduino/PlatformIO | `pio run -e <env>` |
| `platformio.ini` (legacy env `master_a2dp`, `satellite_left`, `satellite_right`) | Arduino/PlatformIO | `pio run -e <env>` (не в CI) |

### Host-тесты

| Команда | Окружение |
|---|---|
| `make -C test test` | gcc, make, Linux/macOS |
| `g++ -std=c++17 ...` (ручная компиляция) | Windows (MinGW) |

---

## 6. Acceptance criteria Этапа 0

- [x] `.github/workflows/ci.yml` создан с matrix-job `build-matrix` (5 джоб: `host-tests`, `arduino-build-master`, `arduino-build-satellite`, `idf-build-master`, `idf-build-satellite`).
- [x] `platformio.ini` дополнен env `master_s3_wifi` и `satellite_s3_left` (pioarduino 55.03.311).
- [x] `docs/adr/0000-migration-baseline.md` содержит список файлов `common/`, граф зависимостей, покрытие тестами.
- [ ] CI зелёный на `main` со всеми пятью джобами (после мержа PR Этапа 0).
- [ ] Отчёт покрытия `gcov`/`llvm-cov` по `test/unit` сохранён как artifact CI.

---

## 7. Риски

| Риск | Снижение |
|---|---|
| Arduino-сборка не проходит из-за отсутствующих исходников `firmware/master_s3/src/` | Источники добавляются на Этапе 5; на Этапе 0 env созданы как заготовка |
| IDF-сборка требует ESP-IDF v5.3.1, не установлен на всех машинах разработчиков | Сборка оставлена CI; локальная проверка через host-тесты |
| `generated_config.h` не коммитится (gitignored), требует `config.env` | CI генерирует через `scripts/generate_config.py` перед сборкой |

---

## 8. Следующие шаги

1. Открыть PR Этапа 0 (ветка `feature/etape-0-ci-baseline` → `main`).
2. Дождаться ревью и мержа (CI должен быть зелёным).
3. Перейти к Этапу 1 (`protocol/` — спецификация + codec, golden-тесты).
