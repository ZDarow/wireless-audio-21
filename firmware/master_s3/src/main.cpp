// main.cpp — мастер-узел Wireless Audio 2.1 на ESP32-S3 (сабвуфер).
// Тонкий адаптер: вызывает apps/master/master_app.h (бизнес-логика).
// Вся бизнес-логика — в apps/master/master_app.cpp.
#include <Arduino.h>
#include "apps/master/master_app.h"

void setup() {
    Serial.begin(115200);
    while (!Serial && millis() < 2000) { /* ждём Serial */ }
    master_app_init();
}

void loop() {
    master_app_loop();
}
