// main.cpp — мастер-узел Wireless Audio 2.1 на ESP32-S3 (сабвуфер), Etapa 5.
//
// Адаптер над core/ (DSP/transport/config) + platform/arduino/ (HAL).
// main.cpp содержит только Arduino setup/loop wiring;
// вся бизнес-логика — в master_app.cpp.
#include <Arduino.h>
#include "master_app.h"

void setup() {
    Serial.begin(115200);
    while (!Serial && millis() < 2000) { /* ждём Serial */ }
    master_app_init();
}

void loop() {
    master_app_loop();
}
