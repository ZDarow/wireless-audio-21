// main.cpp — правый сателлит Wireless Audio 2.1 на ESP32-S3.
// Адаптер над apps/satellite_right/.
#include <Arduino.h>
#include "apps/satellite_right/satellite_right_app.h"

void setup() {
    Serial.begin(115200);
    satellite_right_app_init();
}

void loop() {
    satellite_right_app_loop();
}
