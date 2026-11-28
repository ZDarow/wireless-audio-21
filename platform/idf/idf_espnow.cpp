// idf_espnow.cpp — реализация IEspNow поверх ESP-IDF ESP-NOW.
#include "wa/platform/i_espnow.hpp"

#include "esp_now.h"
#include "esp_wifi.h"
#include <string.h>

namespace audio21::platform::idf {

class IdfEspNow : public audio21::platform::IEspNow {
public:
    ~IdfEspNow() override { end(); }

    static IdfEspNow* g_instance;

    bool begin() override {
        wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
        if (esp_wifi_init(&cfg) != ESP_OK) return false;
        if (esp_wifi_set_mode(WIFI_MODE_STA) != ESP_OK) return false;
        if (esp_wifi_start() != ESP_OK) return false;
        return esp_now_init() == ESP_OK;
    }

    void end() override { esp_now_deinit(); }

    bool send_mac(const MacAddr& dst, const uint8_t* data, size_t len) override {
        uint8_t addr[6];
        for (int i = 0; i < 6; i++) addr[i] = dst[i];
        return esp_now_send(addr, data, len) == ESP_OK;
    }

    bool send_broadcast(const uint8_t* data, size_t len) override {
        uint8_t addr[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
        return esp_now_send(addr, data, len) == ESP_OK;
    }

    void on_recv(EspNowRxCallback cb) override {
        m_rx_cb = std::move(cb);
        g_instance = this;
        esp_now_register_recv_cb([](const esp_now_recv_info* recv_info, const uint8_t* data,
                                     int len) {
            MacAddr addr;
            for (int i = 0; i < 6; i++) addr[i] = recv_info->src_addr[i];
            if (g_instance && g_instance->m_rx_cb) g_instance->m_rx_cb(data, len, addr);
        });
    }

    bool set_pmk(const uint8_t* pmk, size_t len) override {
        if (len != 16) return false;
        return esp_now_set_pmk((uint8_t*)pmk) == ESP_OK;
    }

    bool set_lmk(const MacAddr& peer, const uint8_t* lmk, size_t len) override {
        if (len != 16) return false;
        uint8_t addr[6];
        for (int i = 0; i < 6; i++) addr[i] = peer[i];
        esp_now_peer_info_t peerInfo{};
        memcpy(peerInfo.peer_addr, addr, 6);
        peerInfo.encrypt = true;
        memcpy(peerInfo.lmk, lmk, 16);
        return esp_now_add_peer(&peerInfo) == ESP_OK;
    }

    bool add_peer(const MacAddr& peer, bool encrypt = true) override {
        uint8_t addr[6];
        for (int i = 0; i < 6; i++) addr[i] = peer[i];
        esp_now_peer_info_t peerInfo{};
        memcpy(peerInfo.peer_addr, addr, 6);
        peerInfo.channel = 0;
        peerInfo.encrypt = encrypt;
        return esp_now_add_peer(&peerInfo) == ESP_OK;
    }

    bool remove_peer(const MacAddr& peer) override {
        uint8_t addr[6];
        for (int i = 0; i < 6; i++) addr[i] = peer[i];
        return esp_now_del_peer(addr) == ESP_OK;
    }

    void poll() override {}

private:
    EspNowRxCallback m_rx_cb;
};

IdfEspNow* IdfEspNow::g_instance = nullptr;

audio21::platform::IEspNow* create_espnow() {
    return new IdfEspNow();
}

} // namespace audio21::platform::idf
