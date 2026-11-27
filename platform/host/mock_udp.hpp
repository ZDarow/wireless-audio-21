// mock_udp.hpp — мок IUdp для хост-тестов.
// Чистый C++17, без Arduino/IDF.
#pragma once

#include "wa/platform/i_udp.hpp"

#include <functional>
#include <mutex>
#include <string>
#include <vector>

namespace audio21::platform::host {

class MockUdp : public IUdp {
public:
    bool bind(uint16_t port) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_bound_port = port;
        m_bound = true;
        return true;
    }

    bool send(const UdpAddr& dst, const uint8_t* data, size_t len) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_last_dst = dst;
        m_last_payload.assign(data, data + len);
        m_sent_count++;
        if (m_rx_cb) {
            // Эхо: вызываем callback с теми же данными (loopback).
            auto cb = m_rx_cb;
            lock.unlock();
            cb(data, len, dst);
        }
        return true;
    }

    void on_recv(UdpRxCallback cb) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_rx_cb = std::move(cb);
    }

    void poll() override {}
    void close() override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_bound = false;
    }

    uint16_t bound_port() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_bound_port;
    }
    bool is_bound() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_bound;
    }
    size_t sent_count() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_sent_count;
    }
    const UdpAddr& last_dst() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_last_dst;
    }
    const std::vector<uint8_t>& last_payload() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_last_payload;
    }

    // Внести входящий пакет (имитация приёма от сети).
    void inject_rx(const uint8_t* data, size_t len, const UdpAddr& src) {
        UdpRxCallback cb;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            cb = m_rx_cb;
        }
        if (cb) cb(data, len, src);
    }

private:
    mutable std::mutex m_mutex;
    UdpRxCallback m_rx_cb;
    bool m_bound = false;
    uint16_t m_bound_port = 0;
    UdpAddr m_last_dst{};
    std::vector<uint8_t> m_last_payload;
    size_t m_sent_count = 0;
};

} // namespace audio21::platform::host
