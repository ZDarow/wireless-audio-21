// satellite_left_app.h — бизнес-логика левого сателлита.
// Принадлежит apps/satellite_left/ (ADR 0002). Тонкий слой над core/ + platform/.
#pragma once

#include <Arduino.h>
#include "wa/platform/i_time.hpp"
#include "wa/platform/i_nvs.hpp"
#include "wa/platform/i_espnow.hpp"
#include "wa/platform/i_udp.hpp"
#include "wa/platform/i_i2s.hpp"
#include "wa/platform/i_web.hpp"
#include "wa/platform/i_console.hpp"

void satellite_left_app_init(void);
void satellite_left_app_loop(void);
