// master_app.h — бизнес-логика мастера (сабвуфер).
// Принадлежит apps/master/ (ADR 0002). Тонкий слой над core/ + platform/.
// Инициализация и loop мастера: core/ DSP + platform/arduino/ HAL.
#pragma once

#include <Arduino.h>
#include "wa/platform/i_time.hpp"
#include "wa/platform/i_nvs.hpp"
#include "wa/platform/i_espnow.hpp"
#include "wa/platform/i_udp.hpp"
#include "wa/platform/i_i2s.hpp"
#include "wa/platform/i_web.hpp"
#include "wa/platform/i_console.hpp"

// Инициализация мастера: загрузка конфига, DSP, Wi-Fi, ESP-NOW, I2S, UDP, Web.
void master_app_init(void);

// Основной цикл мастера (вызывается из Arduino loop()).
void master_app_loop(void);
