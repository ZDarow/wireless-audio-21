// i_udp.hpp — интерфейс UDP сокета.
// Чистый C++17, без Arduino/IDF.
#pragma once

#include <cstdint>
#include <cstddef>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

namespace audio21::platform {

// Адрес UDP: IP (4 байта) + порт.
struct UdpAddr {
    uint8_t ip[4] = {0, 0, 0, 0};
    uint16_t port = 0;

    bool operator==(const UdpAddr& o) const {
        return port == o.port && memcmp(ip, o.ip, 4) == 0;
    }
};

// Callback на приём пакета.
using UdpRxCallback = std::function<void(const uint8_t* data, size_t len,
                                         const UdpAddr& src)>;

class IUdp {
public:
    virtual ~IUdp() = default;

    // Привязать сокет к локальному порту. Возвращает true при успехе.
    virtual bool bind(uint16_t port) = 0;
    // Отправить данные на адрес. Возвращает true при успехе.
    virtual bool send(const UdpAddr& dst, const uint8_t* data, size_t len) = 0;
    // Установить callback на приём.
    virtual void on_recv(UdpRxCallback cb) = 0;
    // Обработать входящие пакеты (неблокирующий опрос).
    virtual void poll() = 0;
    // Закрыть сокет.
    virtual void close() = 0;
};

} // namespace audio21::platform
