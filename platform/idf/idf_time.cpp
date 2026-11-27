// idf_time.cpp — реализация ITime поверх ESP-IDF esp_timer.
#include "wa/platform/i_time.hpp"

#include "esp_timer.h"

namespace audio21::platform::idf {

class IdfTime : public audio21::platform::ITime {
public:
    uint64_t now_us() override { return esp_timer_get_time(); }
    uint64_t now_ms() override { return esp_timer_get_time() / 1000ULL; }
};

audio21::platform::ITime* create_time() {
    return new IdfTime();
}

} // namespace audio21::platform::idf
