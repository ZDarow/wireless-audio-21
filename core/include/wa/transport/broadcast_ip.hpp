// broadcast_ip.hpp — чистая логика вычисления broadcast-адреса IPv4.
// Header-only, без зависимостей от Arduino.
#pragma once

#include <stdint.h>

namespace audio21 {

inline void computeBroadcastAddress(const uint8_t ip[4], const uint8_t mask[4],
                                    uint8_t out[4]) {
    for (int i = 0; i < 4; i++) {
        out[i] = static_cast<uint8_t>((ip[i] & mask[i]) | (~mask[i] & 0xFF));
    }
}

} // namespace audio21
