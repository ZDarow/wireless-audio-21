// mock_web.hpp — мок IWeb для хост-тестов.
// Чистый C++17, без Arduino/IDF.
#pragma once

#include "wa/platform/i_web.hpp"

#include <functional>
#include <map>
#include <mutex>
#include <string>

namespace audio21::platform::host {

class MockWeb : public IWeb {
public:
    bool begin(uint16_t port) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_port = port;
        m_begun = true;
        return true;
    }

    void end() override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_begun = false;
    }

    void on(const std::string& path, HttpHandler handler) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_handlers[path] = std::move(handler);
    }

    void poll() override {}

    bool is_begun() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_begun;
    }
    uint16_t port() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_port;
    }

    std::string handle(const std::string& path, const std::string& body) {
        HttpHandler h;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            auto it = m_handlers.find(path);
            if (it == m_handlers.end()) return "404";
            h = it->second;
        }
        return h(path, body);
    }

private:
    mutable std::mutex m_mutex;
    bool m_begun = false;
    uint16_t m_port = 0;
    std::map<std::string, HttpHandler> m_handlers;
};

} // namespace audio21::platform::host
