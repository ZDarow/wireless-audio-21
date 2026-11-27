// mock_i2s.hpp — мок II2s для хост-тестов.
// Чистый C++17, без Arduino/IDF.
#pragma once

#include "wa/platform/i_i2s.hpp"

#include <cstdint>
#include <cstddef>
#include <mutex>
#include <vector>

namespace audio21::platform::host {

class MockI2s : public II2s {
public:
    bool init(const I2sPins& pins, const I2sConfig& cfg) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pins = pins;
        m_cfg = cfg;
        m_initialized = true;
        m_written_samples.clear();
        return true;
    }

    void write(const int16_t* samples, size_t n,
               uint32_t timeout_ms = 100) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_written_samples.insert(m_written_samples.end(), samples, samples + n);
    }

    void silence(size_t n_frames, uint32_t timeout_ms = 100) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        for (size_t i = 0; i < n_frames; i++) {
            m_written_samples.push_back(0);
        }
    }

    void deinit() override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_initialized = false;
    }

    bool is_initialized() const override {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_initialized;
    }

    const I2sPins& pins() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_pins;
    }
    const I2sConfig& cfg() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_cfg;
    }
    size_t written_count() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_written_samples.size();
    }
    const std::vector<int16_t>& written_samples() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_written_samples;
    }
    void clear_written() {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_written_samples.clear();
    }

private:
    mutable std::mutex m_mutex;
    I2sPins m_pins{};
    I2sConfig m_cfg{};
    bool m_initialized = false;
    std::vector<int16_t> m_written_samples;
};

} // namespace audio21::platform::host
