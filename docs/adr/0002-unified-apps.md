# ADR 0002: Единая структура приложений (apps/ vs firmware/)

Статус: Принято  
Дата: 27.11.2026

## Контекст

В процессе миграции с header-only `firmware/common/` на модульную архитектуру `core/` + `platform/` + `protocol/` возник вопрос: где располагается бизнес-логика приложений (мастер, сателлиты)?

На момент решения существуют две структуры:
1. `firmware/master_s3/src/`, `firmware/satellite_s3_left/src/`, `firmware/satellite_s3_right/src/` — Arduino-адаптеры (существующие)
2. `apps/master/`, `apps/satellite/` — целевая структура (запланирована, не создана)

Параллельно ведётся миграция на чистый ESP-IDF в `firmware/master_s3_idf/`, `firmware/satellite_s3_idf_left/`, `firmware/satellite_s3_idf_right/`.

## Решение

Бизнес-логика приложений выносится в `apps/`:
- `apps/master/` — master_app.{h,cpp} + main.cpp (мастер, сабвуфер)
- `apps/satellite_left/` — сателлит левый
- `apps/satellite_right/` — сателлит правый

`apps/` содержит только тонкий слой над `core/` + `platform/`, без дублирования логики.

### Что остаётся в `firmware/`

- `firmware/master_s3_idf/` — ESP-IDF проект мастера (собирается через `idf.py`)
- `firmware/satellite_s3_idf_left/`, `firmware/satellite_s3_idf_right/` — ESP-IDF проекты сателлитов
- `firmware/master_s3/` — Arduino-адаптер (переходный, будет удалён на Этапе 7)
- `firmware/master/` — legacy A2DP-стенд (C0.2, отладочный, вне поставки)
- `firmware/satellite/` — legacy сателлиты (отладочные, вне поставки)
- `firmware/common/` — будет очищен на Этапе 7 (оставятся только platform-специфичные заголовки)

### Связь между слоями

```
apps/          — бизнес-логика (master_app, спутники)
  ↑ зависит от
core/          — чистый DSP, транспорт, конфиг (header-only, без железа)
  ↑ зависит от
protocol/      — спецификация wire-формата
  ↑ независим
platform/      — HAL интерфейсы + реализации (Arduino, IDF, host/mocks)
```

### Критерий применимости

Модуль belongs в `apps/` если:
1. Содержит `main.cpp` / `app_main()` — точка входа прошивки
2. Использует `core/` + `platform/` через `#include` и абстрактные интерфейсы
3. Не содержит DSP-логики (она в `core/`)
4. Не содержит платформенно-зависимого кода (он в `platform/`)

## Критерий готовности

- `apps/master/main.cpp` компилируется и запускается на хосте (через `platform/host` mocks)
- `apps/satellite_left/` и `apps/satellite_right/` аналогично
- `git grep "firmware/master_s3/src/master_app"` не находит ссылок вне `apps/`

## Альтернативы, рассмотренные

| Альтернатива | Почему отброшена |
|--------------|------------------|
| Оставить логику в `firmware/master_s3/src/` | Смешивает точки входа (`main.cpp`) с бизнес-логикой (`master_app`), нарушает разделение `apps/` vs `firmware/` |
| Препроцессорный `#ifdef MASTER` / `#ifdef SATELLITE` в общем коде | Нарушает чистоту `core/`, усложняет тестирование |

## Связанные файлы

- `apps/master/`, `apps/satellite_left/`, `apps/satellite_right/` (создаются на Этапе 5)
- `core/`, `platform/`, `protocol/`
- `firmware/master_s3/src/master_app.{h,cpp}` (переходный, удаляется на Этапе 7)