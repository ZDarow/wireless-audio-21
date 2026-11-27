// i_i2s.hpp — интерфейс I2S вывода (для PCM на ЦАП).
// Чистый C++17, без Arduino/IDF.
#pragma once

#include <cstdint>
#include <cstddef>

namespace audio21::platform {

// Конфигурация пинов I2S.
struct I2sPins {
    int bck = 0;
    int ws = 0;
    int data = 0;
};

// Конфигурация I2S потока.
struct I2sConfig {
    uint32_t sample_rate = 48000;
    uint8_t bits_per_sample = 16;
    uint8_t channels = 1;       // 1 = моно, 2 = стерео
    bool mono_dup_stereo = true; // дублировать моно в стерео (L=R)
};

class II2s {
public:
    virtual ~II2s() = default;

    // Инициализировать I2S в режиме master TX. Возвращает true при успехе.
    virtual bool init(const I2sPins& pins, const I2sConfig& cfg) = 0;
    // Записать сэмплы. Для моно: samples — моно-семплы. Для стерео: пары {L, R}.
    // n — число сэмплов (моно) или пар (стерео).
    virtual void write(const int16_t* samples, size_t n,
                       uint32_t timeout_ms = 100) = 0;
    // Выдать тишину (n кадров).
    virtual void silence(size_t n_frames, uint32_t timeout_ms = 100) = 0;
    // Остановить/освободить I2S.
    virtual void deinit() = 0;
    // Проверка инициализации.
    virtual bool is_initialized() const = 0;
};

} // namespace audio21::platform
