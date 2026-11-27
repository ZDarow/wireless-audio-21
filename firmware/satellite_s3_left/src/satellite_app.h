// satellite_app.h — общая логика спутника (Этап 5).
// Приём аудио от мастера по ESP-NOW → JitterBuffer → DelayLine → VolumeControl → I2S.
// Сторона (left/right) определяется макросом AUDIO_SATELLITE_SIDE (0=left, 1=right).
#pragma once

#include <Arduino.h>
#include "wa/platform/i_time.hpp"
#include "wa/platform/i_espnow.hpp"
#include "wa/platform/i_i2s.hpp"

// Инициализация спутника.
void satellite_app_init(int side);

// Основной цикл спутника (вызывается из Arduino loop()).
void satellite_app_loop(void);
