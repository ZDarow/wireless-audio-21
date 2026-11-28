// idf_udp.cpp — реализация IUdp поверх ESP-IDF lwIP UDP.
#include "wa/platform/i_udp.hpp"

#include "esp_netif.h"
#include "esp_netif_net_stack.h"
#include "lwip/sockets.h"
#include <cstring>
#include <vector>

namespace audio21::platform::idf {

class IdfUdp : public audio21::platform::IUdp {
public:
    ~IdfUdp() override { close(); }

    bool bind(uint16_t port) override {
        close();
        m_sock = socket(AF_INET, SOCK_DGRAM, 0);
        if (m_sock < 0) return false;
        // Non-blocking
        int flags = fcntl(m_sock, F_GETFL, 0);
        fcntl(m_sock, F_SETFL, flags | O_NONBLOCK);
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
        addr.sin_port = htons(port);
        return ::bind(m_sock, (sockaddr*)&addr, sizeof(addr)) == 0;
    }

    bool send(const UdpAddr& dst, const uint8_t* data, size_t len) override {
        if (m_sock < 0) return false;
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(dst.port);
        addr.sin_addr.s_addr =
            htonl(((uint32_t)dst.ip[0] << 24) | ((uint32_t)dst.ip[1] << 16) |
                  ((uint32_t)dst.ip[2] << 8) | dst.ip[3]);
        return sendto(m_sock, data, len, 0, (sockaddr*)&addr, sizeof(addr)) >= 0;
    }

    void on_recv(UdpRxCallback cb) override { m_rx_cb = std::move(cb); }

    void poll() override {
        if (m_sock < 0 || !m_rx_cb) return;
        sockaddr_in src{};
        socklen_t src_len = sizeof(src);
        uint8_t buf[1500];
        int len = recvfrom(m_sock, buf, sizeof(buf), MSG_DONTWAIT,
                           (sockaddr*)&src, &src_len);
        if (len > 0) {
            UdpAddr addr;
            uint32_t ip = ntohl(src.sin_addr.s_addr);
            addr.ip[0] = (ip >> 24) & 0xFF;
            addr.ip[1] = (ip >> 16) & 0xFF;
            addr.ip[2] = (ip >> 8) & 0xFF;
            addr.ip[3] = ip & 0xFF;
            addr.port = ntohs(src.sin_port);
            m_rx_cb(buf, len, addr);
        }
    }

    void close() override {
        if (m_sock >= 0) {
            ::close(m_sock);
            m_sock = -1;
        }
    }

private:
    int m_sock = -1;
    UdpRxCallback m_rx_cb;
};

audio21::platform::IUdp* create_udp() {
    return new IdfUdp();
}

} // namespace audio21::platform::idf
