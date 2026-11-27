// mock_console.hpp — мок IConsole для хост-тестов.
// Чистый C++17, без Arduino/IDF.
#pragma once

#include "wa/platform/i_console.hpp"

#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace audio21::platform::host {

class MockConsole : public IConsole {
public:
    bool begin(uint32_t baudrate) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_baudrate = baudrate;
        m_begun = true;
        return true;
    }

    void end() override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_begun = false;
    }

    void on(const std::string& name, ConsoleCommandHandler handler) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_handlers[name] = std::move(handler);
    }

    void poll() override {}

    bool is_begun() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_begun;
    }
    uint32_t baudrate() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_baudrate;
    }

    // Внести входящую команду (имитация ввода через Serial).
    void inject_line(const std::string& line) {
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
            if (it == m_handlers.end()) return;
            h = it->second;
        }
        std::vector<std::string> cmd_args(args.begin() + 1, args.end());
        ConsoleResult r = h(cmd_args);
        std::lock_guard<std::mutex> lock(m_mutex);
        m_last_output = r.output;
        m_last_ok = r.ok;
        m_command_count++;
    }

    const std::string& last_output() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_last_output;
    }
    bool last_ok() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_last_ok;
    }
    size_t command_count() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_command_count;
    }

private:
    mutable std::mutex m_mutex;
    bool m_begun = false;
    uint32_t m_baudrate = 115200;
    std::map<std::string, ConsoleCommandHandler> m_handlers;
    std::string m_last_output;
    bool m_last_ok = false;
    size_t m_command_count = 0;
};

} // namespace audio21::platform::host
