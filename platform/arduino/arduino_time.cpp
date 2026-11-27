// arduino_time.cpp — реализация ITime поверх Arduino millis()/micros().
#include "wa/platform/i_time.hpp"

#include <Arduino.h>

namespace audio21::platform::arduino {

class ArduinoTime : public audio21::platform::ITime {
public:
    uint64_t now_us() override { return micros(); }
    uint64_t now_ms() override { return millis(); }
};

audio21::platform::ITime* create_time() {
    return new ArduinoTime();
}

} // namespace audio21::platform::arduino
