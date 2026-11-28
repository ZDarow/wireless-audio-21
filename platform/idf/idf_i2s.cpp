// idf_i2s.cpp — реализация II2s поверх ESP-IDF esp_driver_i2s.
#include "wa/platform/i_i2s.hpp"

#include "driver/i2s_std.h"

#include "freertos/FreeRTOS.h"

namespace audio21::platform::idf {

class IdfI2s : public audio21::platform::II2s {
public:
    ~IdfI2s() override { deinit(); }

    bool init(const I2sPins& pins, const I2sConfig& cfg) override {
        deinit();
        i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(
            I2S_NUM_0, I2S_ROLE_MASTER);
        if (i2s_new_channel(&chan_cfg, &m_tx, nullptr) != ESP_OK)
            return false;
        i2s_std_config_t std_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(
            I2S_DATA_BIT_WIDTH_16BIT,
            cfg.channels == 2 ? I2S_SLOT_MODE_STEREO : I2S_SLOT_MODE_MONO);
        std_cfg.slot_cfg.data_bit_width = (i2s_data_bit_width_t)I2S_DATA_BIT_WIDTH_16BIT;
        std_cfg.slot_cfg.slot_mode = cfg.channels == 2 ? I2S_SLOT_MODE_STEREO : I2S_SLOT_MODE_MONO;
        std_cfg.clk_cfg.sample_rate_hz = cfg.sample_rate;
        std_cfg.gpio_cfg.bclk = (gpio_num_t)pins.bck;
        std_cfg.gpio_cfg.ws = (gpio_num_t)pins.ws;
        std_cfg.gpio_cfg.dout = (gpio_num_t)pins.data;
        std_cfg.gpio_cfg.mclk = I2S_GPIO_UNUSED;
        std_cfg.gpio_cfg.din = I2S_GPIO_UNUSED;
        if (i2s_channel_init_std_mode(m_tx, &std_cfg) != ESP_OK) return false;
        if (i2s_channel_enable(m_tx) != ESP_OK) return false;
        m_pins = pins;
        m_cfg = cfg;
        m_initialized = true;
        return true;
    }

    void write(const int16_t* samples, size_t n,
               uint32_t timeout_ms = 100) override {
        if (!m_initialized) return;
        size_t bytes = n * sizeof(int16_t);
        size_t written = 0;
        i2s_channel_write(m_tx, samples, bytes, &written,
                          pdMS_TO_TICKS(timeout_ms));
    }

    void silence(size_t n_frames, uint32_t timeout_ms = 100) override {
        if (!m_initialized) return;
        int16_t zero = 0;
        for (size_t i = 0; i < n_frames; i++) {
            write(&zero, 1, timeout_ms);
        }
    }

    void deinit() override {
        if (m_tx) {
            i2s_channel_disable(m_tx);
            i2s_del_channel(m_tx);
            m_tx = nullptr;
        }
        m_initialized = false;
    }

    bool is_initialized() const override { return m_initialized; }

private:
    i2s_chan_handle_t m_tx = nullptr;
    I2sPins m_pins{};
    I2sConfig m_cfg{};
    bool m_initialized = false;
};

audio21::platform::II2s* create_i2s() {
    return new IdfI2s();
}

} // namespace audio21::platform::idf
