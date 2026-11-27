# ADR 0001: Разделение core/ и platform/

Статус: Принято
Дата: 27.11.2026

## Контекст

Проект `wireless-audio-21` мигрирует из структуры header-only `firmware/common/` + параллельных прошивок Arduino/ESP-IDF к целевой архитектуре «единое ядро `core/` + тонкий HAL `platform/` + единая спецификация `protocol/`» (см. ТЗ.md, Этап 3).

Задача Этапа 3 — вынести модули без зависимостей от Arduino/IDF/FreeRTOS из `firmware/common/` в `core/`, чтобы они компилировались и тестировались на хосте без железа.

## Решение

Создана директория `core/` со следующей структурой:

```
core/
  include/wa/
    dsp/          — чистый DSP (кроссовер, громкость, конвейер, задержка, джиттер, дрейф)
    transport/    — чистый транспорт (форматы пакетов, абстрактный ITransport, auth/Hash)
    config/       — структуры конфигурации узла (без дефолтных секретов)
    util/         — зарезервировано (пусто на этом этапе)
  src/            — пусто (все модули header-only)
  CMakeLists.txt  — библиотека wa_core (INTERFACE, C++17)
```

### Что перенесено из `firmware/common/` (без изменения логики)

| Модуль | Источник | Назначение |
|--------|----------|------------|
| `wa/dsp/volume_control.hpp` | `firmware/common/audio/volume_control.h` | Громкость + мягкий фейд |
| `wa/dsp/crossover.hpp` | `firmware/common/audio/crossover.h` | Биквадовый кроссовер LPF/HPF |
| `wa/dsp/delay_line.hpp` | `firmware/common/audio/delay_line.h` | Линия задержки int16 PCM |
| `wa/dsp/jitter_buffer.hpp` | `firmware/common/audio/jitter_buffer.h` | Компенсация джиттера |
| `wa/dsp/drift_correction.hpp` | `firmware/common/audio/drift_correction.h` | Дрейф-коррекция сателлита |
| `wa/dsp/pcm_pipeline.hpp` | `firmware/common/audio/pcm_pipeline.h` | DSP-конвейер мастера |
| `wa/transport/audio_packet.hpp` | `firmware/common/transport/audio_packet.h` | Формат аудио-пакета (ESP-NOW) |
| `wa/transport/broadcast_ip.hpp` | `firmware/common/transport/broadcast_ip.h` | Вычисление broadcast IPv4 |
| `wa/transport/transport.hpp` | `firmware/common/transport/transport.h` | Абстрактный интерфейс ITransport |
| `wa/transport/auth.hpp` | `firmware/common/web/auth.h` | SHA-256, HMAC, PBKDF2, пароли, CSRF |
| `wa/transport/udp_audio_packet.hpp` | `firmware/common/transport/udp_audio_packet.h` | Формат UDP-пакета смартфон→мастер |
| `wa/config/node_config.hpp` | `firmware/common/config/node_config.h` | Структуры конфигурации узла |

### Что НЕ перенесено (остаётся в `firmware/common/` до Этапа 4)

- `espnow.h` — зависит от ESP-NOW (ESP-IDF/Arduino)
- `udp_audio_receiver.h` — зависит от UDP/网络 стека платформы
- `web_server.h` — веб-сервер, зависит от веб-фреймворка платформы
- `storage.h` — NVS/Preferences, зависит от платформы
- `console.h`, `ui/` — платформенный ввод-вывод
- `generated/` — сгенерированный конфиг

### CMake

`core/CMakeLists.txt` объявляет библиотеку `wa_core` (INTERFACE, только заголовки, C++17). Подключается через `target_link_libraries(app PRIVATE wa_core)` в любом проекте (фirmware, apps, тесты).

### Host-тесты

Все 7 существующих host-тестов переключены на `#include` из `core/`:
- `test/audio_filter_test.cpp`
- `test/pcm_pipeline_test.cpp`
- `test/drift_correction_test.cpp`
- `test/auth_test.cpp`
- `test/transport_packet_test.cpp`
- `test/util_test.cpp`
- `test/udp_audio_receiver_test.cpp`

`test/Makefile` содержит `-I../core/include` вместо старых путей в `firmware/common/`.

## Критерий «что можно класть в core»

Модуль подходит для `core/` только если:

1. **Header-only** (или имеет `.cpp` без зависимостей от платформы),
2. **Не включает** `<Arduino.h>`, `<esp_*.h>`, `<freertos/*.h>`, `<Preferences.h>`,
3. **Не вызывает** функции Arduino/ESP-IDF (`millis()`, `Serial`, `esp_now_*`, `i2s_*`, и т.п.),
4. **Не использует** макросы `ESP_PLATFORM`, `ARDUINO`, `FREERTOS` в логике,
5. **Компилируется чистым g++/clang++** без ESP-IDF/PlatformIO.

Модули, нарушающие эти правила, остаются в `firmware/` или переносятся в `platform/` на Этапе 4.

## Last resort

Линтер include-графа в CI (Этап 3, acceptance criterion) проверяет: в `core/` нет запрещённых заголовков. Проверка — `grep -r` по `core/` на `<Arduino.h>`, `<esp_`, `<freertos/`.
