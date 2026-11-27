// i_time.hpp — интерфейс монотонных часов.
// Чистый C++17, без Arduino/IDF.
#pragma once

#include <cstdint>

namespace audio21::platform {

class ITime {
public:
    virtual ~ITime() = default;

    // Текущее время в микросекундах (монотонное).
    virtual uint64_t now_us() = 0;
    // Текущее время в миллисекундах (монотонное).
    virtual uint64_t now_ms() = 0;
};

} // namespace audio21::platform
