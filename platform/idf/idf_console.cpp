// idf_console.cpp — реализация IConsole поверх ESP-IDF UART.
// Чистый C++17 + ESP-IDF UART API.
#include "wa/platform/i_console.hpp"

#include <driver/uart.h>
#include <esp_log.h>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace audio21::platform::idf {

static const char *TAG = "console";

class IdfConsole : public audio21::platform::IConsole {
public:
    ~IdfConsole() override { end(); }

    bool begin(uint32_t baudrate) override {
        uart_config_t uart_config = {};
        uart_config.baud_rate = baudrate;
        uart_config.data_bits = UART_DATA_8_BITS;
        uart_config.parity = UART_PARITY_DISABLE;
        uart_config.stop_bits = UART_STOP_BITS_1;
        uart_config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;

        esp_err_t ret = uart_param_config(UART_NUM_0, &uart_config);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "uart_param_config failed: %s", esp_err_to_name(ret));
            return false;
        }
        ret = uart_set_pin(UART_NUM_0, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE,
                           UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "uart_set_pin failed: %s", esp_err_to_name(ret));
            return false;
        }
        ret = uart_driver_install(UART_NUM_0, 1024, 0, 0, nullptr, 0);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "uart_driver_install failed: %s", esp_err_to_name(ret));
            return false;
        }
        m_baudrate = baudrate;
        m_begun = true;
        return true;
    }

    void end() override {
        if (m_begun) {
            uart_driver_delete(UART_NUM_0);
            m_begun = false;
        }
    }

    void on(const std::string& name,
            ConsoleCommandHandler handler) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_handlers[name] = std::move(handler);
    }

    void poll() override {
        if (!m_begun) return;
        uint8_t buf[128];
        int len = uart_read_bytes(UART_NUM_0, buf, sizeof(buf) - 1, 0);
        if (len <= 0) return;
        buf[len] = '\0';
        for (int i = 0; i < len; i++) {
            char c = (char)buf[i];
            if (c == '\n' || c == '\r') {
                if (!m_line.empty()) {
                    process_line(m_line);
                    m_line.clear();
                }
            } else if (c >= 32 && c < 127) {
                m_line += c;
            } else if (c == '\b' || c == 127) {
                if (!m_line.empty()) m_line.pop_back();
            }
        }
    }

private:
    void process_line(const std::string& line) {
        std::vector<std::string> args;
        size_t start = 0;
        while (start < line.size()) {
            while (start < line.size() && line[start] == ' ') start++;
            if (start >= line.size()) break;
            size_t end = start;
            while (end < line.size() && line[end] != ' ') end++;
            args.push_back(line.substr(start, end - start));
            start = end;
        }
        if (args.empty()) return;

        ConsoleCommandHandler h;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            auto it = m_handlers.find(args[0]);
            if (it == m_handlers.end()) {
                uart_write_bytes(UART_NUM_0, "unknown command\n", 16);
                return;
            }
            h = it->second;
        }
        std::vector<std::string> cmd_args(args.begin() + 1, args.end());
        ConsoleResult r = h(cmd_args);
        if (!r.output.empty()) {
            uart_write_bytes(UART_NUM_0, r.output.c_str(), r.output.size());
            uart_write_bytes(UART_NUM_0, "\n", 1);
        }
    }

    mutable std::mutex m_mutex;
    bool m_begun = false;
    uint32_t m_baudrate = 115200;
    std::map<std::string, ConsoleCommandHandler> m_handlers;
    std::string m_line;
};

audio21::platform::IConsole* create_console() {
    return new IdfConsole();
}

} // namespace audio21::platform::idf
