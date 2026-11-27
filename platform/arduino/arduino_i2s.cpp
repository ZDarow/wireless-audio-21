// arduino_i2s.cpp — реализация II2s поверх Arduino I2S driver.
#include "wa/platform/i_i2s.hpp"

#include <Arduino.h>

#if ESP_ARDUINO_VERSION_MAJOR >= 3
#include "driver/i2s_std.h"
#else
#include "driver/i2s.h"
#endif

namespace audio21::platform::arduino {

class ArduinoI2s : public audio21::platform::II2s {
public:
    ~ArduinoI2s() override { deinit(); }

    bool init(const I2sPins& pins, const I2sConfig& cfg) override {
        deinit();
#if ESP_ARDUINO_VERSION_MAJOR >= 3
        i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(
            I2S_NUM_0, I2S_ROLE_MASTER);
        if (i2s_new_channel(&chan_cfg, &m_tx, nullptr) != ESP_OK)
            return false;
        i2s_std_config_t std_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(
            (i2s_bits_per_sample_t)cfg.bits_per_sample,
            cfg.channels == 2 ? I2S_SLOT_MODE_STEREO : I2S_SLOT_MODE_MONO);
        std_cfg.clk_cfg.sample_rate_hz = cfg.sample_rate;
        std_cfg.gpio_cfg.bck = (gpio_num_t)pins.bck;
        std_cfg.gpio_cfg.ws = (gpio_num_t)pins.ws;
        std_cfg.gpio_cfg.dout = (gpio_num_t)pins.data;
        std_cfg.gpio_cfg.mclk = I2S_GPIO_UNUSED;
        std_cfg.gpio_cfg.din = I2S_GPIO_UNUSED;
        if (i2s_channel_init_std_mode(m_tx, &std_cfg) != ESP_OK) return false;
        if (i2s_channel_enable(m_tx) != ESP_OK) return false;
#else
        i2s_config_t i2s_config = {};
        i2s_config.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
        i2s_config.sample_rate = cfg.sample_rate;
        i2s_config.bits_per_sample =
            cfg.bits_per_sample == 16 ? I2S_BITS_PER_SAMPLE_16BIT
                                      : I2S_BITS_PER_SAMPLE_32BIT;
        i2s_config.channel_format =
            cfg.channels == 2 ? I2S_CHANNEL_FMT_RIGHT_LEFT
                              : I2S_CHANNEL_FMT_RIGHT_LEFT;
        i2s_config.communication_format = I2S_COMM_FORMAT_STAND_I2S;
        i2s_config.dma_buf_count = 8;
        i2s_config.dma_buf_len = 256;
        i2s_config.use_apll = false;
        i2s_config.tx_desc_auto_clear = true;
        if (i2s_driver_install(I2S_NUM_0, &i2s_config, 0, nullptr) != ESP_OK)
            return false;
        i2s_pin_config_t pin_config = {};
        pin_config.bck_io_num = pins.bck;
        pin_config.ws_io_num = pins.ws;
        pin_config.data_out_num = pins.data;
        pin_config.data_in_num = I2S_PIN_NO_CHANGE;
        if (i2s_set_pin(I2S_NUM_0, &pin_config) != ESP_OK) return false;
        m_port = I2S_NUM_0;
#endif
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
#if ESP_ARDUINO_VERSION_MAJOR >= 3
        i2s_channel_write(m_tx, samples, bytes, &written,
                          pdMS_TO_TICKS(timeout_ms));
#else
        i2s_write(m_port, samples, bytes, &written, pdMS_TO_TICKS(timeout_ms));
#endif
    }

    void silence(size_t n_frames, uint32_t timeout_ms = 100) override {
        if (!m_initialized) return;
        int16_t zero = 0;
        for (size_t i = 0; i < n_frames; i++) {
            write(&zero, 1, timeout_ms);
        }
    }

    void deinit() override {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
        if (m_tx) {
            i2s_channel_disable(m_tx);
            i2s_del_channel(m_tx);
            m_tx = nullptr;
        }
#else
        if (m_initialized) {
            i2s_driver_uninstall((i2s_port_t)m_port);
        }
#endif
        m_initialized = false;
    }

    bool is_initialized() const override { return m_initialized; }

private:
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    i2s_chan_handle_t m_tx = nullptr;
#else
    i2s_port_t m_port = I2S_NUM_0;
#endif
    I2sPins m_pins{};
    I2sConfig m_cfg{};
    bool m_initialized = false;
};

audio21::platform::II2s* create_i2s() {
    return new ArduinoI2s();
}

} // namespace audio21::platform::arduino
