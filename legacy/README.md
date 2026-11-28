# Legacy ESP32 прошивки (отладочный стенд C0.2)

> **Статус:** отладочный стенд, вне поставки. Не собирается в CI.
> Целевые прошивки: `firmware/master_s3_idf/`, `firmware/satellite_s3_idf_left/`, `firmware/satellite_s3_idf_right/` (ESP-IDF v6.1).

## Содержимое

| Директория | Описание |
|------------|----------|
| `legacy/master/` | Legacy мастер (A2DP, ESP32-WROVER) — отладочный стенд C0.2 |
| `legacy/satellite/` | Legacy сателлиты (ESP32-WROOM) — отладочные стенды |

## История

Эти прошивки были основными до миграции на ESP32-S3 + ESP-IDF. После миграции (Этапы 1–7) они оставлены как отладочный стенд для проверки регрессий на старом железе.

## Сборка

Собираются через PlatformIO с `espressif32@6.9.0` (core 2.0.17):

```bash
pio run -e master_a2dp      # legacy мастер (A2DP)
pio run -e satellite_left   # legacy левый сателлит
pio run -e satellite_right  # legacy правый сателлит
```

## Ограничения

- A2DP не поддерживается на ESP32-S3 (мастер — сабвуфер принимает Wi-Fi UDP PCM)
- Нет NAPT (режима репитера APSTA) — требуется Arduino core 3.x / IDF 5.5.5
- ESP-NOW без шифрования broadcast (ограничение ESP-IDF)
- Нет аутентификации UDP-аудио (уязвимость V4)

## Перенос на `core/` + `platform/`

При полном уходе с legacy:
1. Все хост-тесты зелёные без `firmware/common/`
2. ESP-IDF сборки стабильны 24+ сек без WDT перезагрузок
3. Все функции покрыты тестами на `core/` + `platform/`

После чего директория `legacy/` может быть удалена или перенесена в тег `v1-esp32`.
