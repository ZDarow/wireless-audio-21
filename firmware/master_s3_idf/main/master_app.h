// master_app.h — основная логика мастера (вынесено из main.cpp на Этап 4).
// Содержит инициализацию и цикл, используя platform-интерфейсы.
#pragma once

#include <memory>
#include <atomic>
#include <stdint.h>
#include "wa/platform/i_time.hpp"
#include "wa/platform/i_nvs.hpp"
#include "wa/platform/i_espnow.hpp"
#include "wa/platform/i_udp.hpp"
#include "wa/platform/i_i2s.hpp"
#include "wa/platform/i_web.hpp"

// Инициализация мастера: загрузка конфига, DSP, Wi-Fi, ESP-NOW, I2S, UDP, Web.
void master_init(audio21::platform::ITime* time,
                 audio21::platform::INvs* nvs,
                 audio21::platform::IEspNow* espnow,
                 audio21::platform::IUdp* udp,
                 audio21::platform::II2s* i2s,
                 audio21::platform::IWeb* web);

// Основной цикл мастера (вызывается из app_main каждые ~10 мс).
void master_loop(void);

// Освобождение ресурсов (при перезагрузке/выключении).
void master_deinit(void);
