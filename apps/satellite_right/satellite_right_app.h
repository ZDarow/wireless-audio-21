// satellite_right_app.h — бизнес-логика правого сателлита.
// Принадлежит apps/satellite_right/ (ADR 0002). Тонкий слой над core/ + platform/.
#pragma once

#include <Arduino.h>
#include "wa/platform/i_time.hpp"
#include "wa/platform/i_nvs.hpp"
#include "wa/platform/i_espnow.hpp"
#include "wa/platform/i_udp.hpp"
#include "wa/platform/i_i2s.hpp"
#include "wa/platform/i_web.hpp"
#include "wa/platform/i_console.hpp"

void satellite_right_app_init(void);
void satellite_right_app_loop(void);
