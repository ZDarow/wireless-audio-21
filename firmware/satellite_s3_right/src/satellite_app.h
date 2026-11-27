// satellite_app.h — спутник правого канала (Этап 5).
#pragma once

#include <Arduino.h>
#include "wa/platform/i_time.hpp"
#include "wa/platform/i_espnow.hpp"
#include "wa/platform/i_i2s.hpp"

void satellite_app_init(int side);
void satellite_app_loop(void);
