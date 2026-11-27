# config/ — секреты и конфигурация узла

Этот каталог содержит шаблоны и инструкции по настройке секретов (пароли, ключи шифрования, токены) для проекта `wireless-audio-21`.

## Три способа задать секреты

### 1. Build-флаги (рекомендуется для CI и разработки)

Передайте значения через компилятор:

```bash
-DWA_WIFI_SSID="MyHomeNetwork" \
-DWA_WIFI_PASSWORD="MyHomePassword" \
-DWA_WIFI_AP_SSID="Audio21-Master" \
-DWA_WIFI_AP_PASSWORD="1234567890" \
-DWA_ESPNOW_PMK="kxnsdboytjhi7ck0" \
-DWA_ESPNOW_LMK="0j5dm1e5k849mjcj" \
-DWA_UDP_AUTH_KEY="lVDNug2wPGAuxjEyjJW6oW3wCNzQAtVr8fLuoFNeiLDd74VS"
```

Макросы `AUDIO_WIFI_SSID` и т.д. в коде автоматически подставляются из `WA_*` префикса через `scripts/generate_config.py`.

Для хост-тестов и локальной разработки используйте флаг `WA_DEV_ALLOW_DEFAULTS=1`, который разрешает пустые значения секретов:

```bash
-DWA_DEV_ALLOW_DEFAULTS=1
```

### 2. `secrets_local.h` (локальный файл, не коммитится)

Создайте файл `config/secrets_local.h` рядом с `secrets.example.h`:

```cpp
#pragma once

#define AUDIO_WIFI_SSID "MyHomeNetwork"
#define AUDIO_WIFI_PASSWORD "MyHomePassword"
#define AUDIO_WIFI_AP_SSID "Audio21-Master"
#define AUDIO_WIFI_AP_PASSWORD "1234567890"
#define AUDIO_ESPNOW_PMK "kxnsdboytjhi7ck0"
#define AUDIO_ESPNOW_LMK "0j5dm1e5k849mjcj"
#define AUDIO_UDP_AUTH_KEY "lVDNug2wPGAuxjEyjJW6oW3wCNzQAtVr8fLuoFNeiLDd74VS"
```

Файл `secrets_local.h` добавляется в `.gitignore` и не попадает в репозиторий.

### 3. NVS при первой загрузке (только на устройстве)

При первом запуске прошивки на ESP32-S3 секреты можно задать через Web UI (`/admin/setup`) или serial-консоль. Значения сохраняются в NVS и используются при последующих перезагрузках. Секреты, заданные через NVS, приоритетнее compile-time значений.

## Обязательные секреты

| Макрос | Назначение | Минимальная длина |
|--------|------------|-------------------|
| `AUDIO_WIFI_SSID` | SSID домашней Wi-Fi сети (STA режим) | 1 символ |
| `AUDIO_WIFI_PASSWORD` | Пароль домашней Wi-Fi сети | 8 символов |
| `AUDIO_WIFI_AP_SSID` | SSID точки доступа мастера | 1 символ |
| `AUDIO_WIFI_AP_PASSWORD` | Пароль точки доступа мастера | 8 символов |
| `AUDIO_ESPNOW_PMK` | ESP-NOW мастер-ключ (PMK) | ровно 16 байт |
| `AUDIO_ESPNOW_LMK` | ESP-NOW локальный ключ пиров (LMK) | ровно 16 байт |
| `AUDIO_UDP_AUTH_KEY` | HMAC-SHA256 ключ для UDP-аудио | минимум 32 символа |
| `AUDIO_OTA_PUBLIC_KEY` | Ed25519 открытый ключ для подписи OTA | 64 hex-символа (или пусто) |

## Сборка без секретов

Если `WA_DEV_ALLOW_DEFAULTS` **не** определён, компиляция упадёт с ошибкой, если любой обязательный секрет не задан. Это защищает от случайной прошивки с дефолтными паролями.

Для локальной разработки определите `WA_DEV_ALLOW_DEFAULTS=1` — тогда секреты могут быть пустыми, и компиляция пройдёт.

## Связанные файлы

- `config/secrets.example.h` — шаблон с пустыми значениями (не содержит валидных секретов)
- `firmware/common/config/node_config.h` — структуры конфигурации, `static_assert` проверки
- `docs/security.md` — раздел «Обязательная настройка перед первым запуском»
