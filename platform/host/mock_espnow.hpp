// mock_espnow.hpp — мок IEspNow для хост-тестов.
// Чистый C++17, без Arduino/IDF.
#pragma once

#include "wa/platform/i_espnow.hpp"

#include <functional>
#include <map>
#include <mutex>
#include <vector>

namespace audio21::platform::host {

class MockEspNow : public IEspNow {
public:
    bool begin() override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_begun = true;
        return true;
    }

    void end() override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_begun = false;
    }

    bool send_mac(const MacAddr& dst, const uint8_t* data, size_t len) override {
        MacAddr last_dst;
        std::vector<uint8_t> last_payload;
        EspNowRxCallback cb;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_last_dst = dst;
            m_last_payload.assign(data, data + len);
            m_sent_count++;
            last_dst = m_last_dst;
            last_payload = m_last_payload;
            cb = m_rx_cb;
        }
        if (cb) cb(data, len, last_dst);
        return true;
    }

    bool send_broadcast(const uint8_t* data, size_t len) override {
        MacAddr last_dst;
        std::vector<uint8_t> last_payload;
        EspNowRxCallback cb;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_last_payload.assign(data, data + len);
            m_last_dst.fill(0xFF);
            last_dst = m_last_dst;
            last_payload = m_last_payload;
            m_sent_count++;
            cb = m_rx_cb;
        }
        if (cb) cb(data, len, last_dst);
        return true;
    }

    void on_recv(EspNowRxCallback cb) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_rx_cb = std::move(cb);
    }

    bool set_pmk(const uint8_t* pmk, size_t len) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (len != 16) return false;
        m_pmk.assign(pmk, pmk + len);
        return true;
    }

    bool set_lmk(const MacAddr& peer, const uint8_t* lmk, size_t len) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (len != 16) return false;
        m_lmks[peer].assign(lmk, lmk + len);
        return true;
    }

    bool add_peer(const MacAddr& peer, bool encrypt = true) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_peers[peer] = encrypt;
        return true;
    }

    bool remove_peer(const MacAddr& peer) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_peers.erase(peer) > 0;
    }

    void poll() override {}

    bool is_begun() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_begun;
    }
    size_t sent_count() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_sent_count;
    }
    const MacAddr& last_dst() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_last_dst;
    }
    const std::vector<uint8_t>& last_payload() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_last_payload;
    }

    void inject_rx(const uint8_t* data, size_t len, const MacAddr& src) {
        EspNowRxCallback cb;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            cb = m_rx_cb;
        }
        if (cb) cb(data, len, src);
    }

private:
    mutable std::mutex m_mutex;
    EspNowRxCallback m_rx_cb;
    bool m_begun = false;
    MacAddr m_last_dst{};
    std::vector<uint8_t> m_last_payload;
    size_t m_sent_count = 0;
    std::vector<uint8_t> m_pmk;
    std::map<MacAddr, std::vector<uint8_t>> m_lmks;
    std::map<MacAddr, bool> m_peers;
};

} // namespace audio21::platform::host
