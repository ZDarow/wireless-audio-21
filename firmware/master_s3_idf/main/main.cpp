// main.cpp — компактный адаптер Этапа 4 (≤100 строк wiring).
// Вся бизнес-логика вынесена в master_app.cpp; platform-реализации — в platform/idf/.
#include <memory>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "esp_netif.h"

#include "wa/platform/i_time.hpp"
#include "wa/platform/i_nvs.hpp"
#include "wa/platform/i_espnow.hpp"
#include "wa/platform/i_udp.hpp"
#include "wa/platform/i_i2s.hpp"
#include "wa/platform/i_web.hpp"
#include "platform/idf/idf_time.hpp"
#include "platform/idf/idf_nvs.hpp"
#include "platform/idf/idf_espnow.hpp"
#include "platform/idf/idf_udp.hpp"
#include "platform/idf/idf_i2s.hpp"
#include "platform/idf/idf_web.hpp"

#include "master_app.h"

extern "C" void app_main(void) {
    nvs_flash_init();
    esp_netif_init();
    esp_event_loop_create_default();

    auto time   = audio21::platform::idf::create_time();
    auto nvs    = audio21::platform::idf::create_nvs();
    auto espnow = audio21::platform::idf::create_espnow();
    auto udp    = audio21::platform::idf::create_udp();
    auto i2s    = audio21::platform::idf::create_i2s();
    auto web    = audio21::platform::idf::create_web();

    master_init(time.get(), nvs.get(), espnow.get(), udp.get(), i2s.get(), web.get());

    TickType_t lastWakeTime = xTaskGetTickCount();
    while (1) {
        master_loop();
        vTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(10));
    }
}
