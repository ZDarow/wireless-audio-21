// arduino_console.cpp — реализация IConsole поверх Arduino Serial.
// Чистый C++17 + Arduino API.
#include "wa/platform/i_console.hpp"

#include <Arduino.h>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace audio21::platform::arduino {

class ArduinoConsole : public audio21::platform::IConsole {
public:
    ~ArduinoConsole() override { end(); }

    bool begin(uint32_t baudrate) override {
        Serial.begin(baudrate);
        m_baudrate = baudrate;
        m_begun = true;
        return true;
    }

    void end() override {
        Serial.end();
        m_begun = false;
    }

    void on(const std::string& name,
            ConsoleCommandHandler handler) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_handlers[name] = std::move(handler);
    }

    void poll() override {
        if (!m_begun) return;
        // Читаем посимвольно пока не придёт '\n'.
        while (Serial.available() > 0) {
            char c = (char)Serial.read();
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
        // Разбиваем на токены по пробелам.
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
                Serial.println("unknown command");
                return;
            }
            h = it->second;
        }
        std::vector<std::string> cmd_args(args.begin() + 1, args.end());
        ConsoleResult r = h(cmd_args);
        if (!r.output.empty()) Serial.println(r.output.c_str());
    }

    mutable std::mutex m_mutex;
    bool m_begun = false;
    uint32_t m_baudrate = 115200;
    std::map<std::string, ConsoleCommandHandler> m_handlers;
    std::string m_line;
};

audio21::platform::IConsole* create_console() {
    return new ArduinoConsole();
}

} // namespace audio21::platform::arduino
