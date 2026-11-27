// arduino_udp.cpp — реализация IUdp поверх Arduino WiFiUDP.
#include "wa/platform/i_udp.hpp"

#include <Arduino.h>
#include <WiFiUdp.h>

namespace audio21::platform::arduino {

class ArduinoUdp : public audio21::platform::IUdp {
public:
    ~ArduinoUdp() override { close(); }

    bool bind(uint16_t port) override {
        if (m_udp) m_udp->stop();
        delete m_udp;
        m_udp = new WiFiUDP();
        return m_udp->begin(port) == 1;
    }

    bool send(const UdpAddr& dst, const uint8_t* data, size_t len) override {
        if (!m_udp) return false;
        m_udp->beginPacket(dst.ip[0], dst.ip[1], dst.ip[2], dst.ip[3],
                           dst.port);
        m_udp->write(data, len);
        return m_udp->endPacket() == 1;
    }

    void on_recv(UdpRxCallback cb) override { m_rx_cb = std::move(cb); }

    void poll() override {
        if (!m_udp) return;
        int size = m_udp->parsePacket();
        if (size > 0) {
            uint8_t ip[4];
            for (int i = 0; i < 4; i++) ip[i] = m_udp->remoteIP()[i];
            uint16_t port = m_udp->remotePort();
            std::vector<uint8_t> buf(size);
            m_udp->read(buf.data(), size);
            UdpAddr addr;
            for (int i = 0; i < 4; i++) addr.ip[i] = ip[i];
            addr.port = port;
            if (m_rx_cb) m_rx_cb(buf.data(), buf.size(), addr);
        }
    }

    void close() override {
        if (m_udp) {
            m_udp->stop();
            delete m_udp;
            m_udp = nullptr;
        }
    }

private:
    WiFiUDP* m_udp = nullptr;
    UdpRxCallback m_rx_cb;
};

audio21::platform::IUdp* create_udp() {
    return new ArduinoUdp();
}

} // namespace audio21::platform::arduino
