// main.cpp — левый сателлит Wireless Audio 2.1 на ESP32-S3.
// Адаптер над apps/satellite_left/.
#include <Arduino.h>
#include "apps/satellite_left/satellite_left_app.h"

void setup() {
    Serial.begin(115200);
    satellite_left_app_init();
}

void loop() {
    satellite_left_app_loop();
}
