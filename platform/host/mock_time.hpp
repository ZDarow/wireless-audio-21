// mock_time.hpp — мок ITime для хост-тестов.
// Чистый C++17, без Arduino/IDF.
#pragma once

#include "wa/platform/i_time.hpp"

#include <cstdint>
#include <atomic>

namespace audio21::platform::host {

class MockTime : public ITime {
public:
    MockTime() : m_now_ms(0), m_now_us(0) {}

    uint64_t now_us() override { return m_now_us.load(); }
    uint64_t now_ms() override { return m_now_ms.load(); }

    void set_ms(uint64_t ms) { m_now_ms.store(ms); }
    void set_us(uint64_t us) { m_now_us.store(us); }
    void advance_ms(uint64_t ms) { m_now_ms.fetch_add(ms); }
    void advance_us(uint64_t us) { m_now_us.fetch_add(us); }

private:
    std::atomic<uint64_t> m_now_ms;
    std::atomic<uint64_t> m_now_us;
};

} // namespace audio21::platform::host
