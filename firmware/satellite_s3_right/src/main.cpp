// main.cpp — спутник правого канала Wireless Audio 2.1 на ESP32-S3, Etapa 5.
//
// Адаптер над core/ (DSP/transport/config) + platform/arduino/ (HAL).
#include <Arduino.h>
#include "satellite_app.h"

void setup() {
    Serial.begin(115200);
    while (!Serial && millis() < 2000) { /* ждём Serial */ }
    satellite_app_init(1); // side = right
}

void loop() {
    satellite_app_loop();
}
