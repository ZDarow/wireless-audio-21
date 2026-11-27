// i_espnow.hpp — интерфейс ESP-NOW транспорта.
// Чистый C++17, без Arduino/IDF.
#pragma once

#include <cstdint>
#include <cstddef>
#include <functional>
#include <array>

namespace audio21::platform {

// MAC-адрес (6 байт).
using MacAddr = std::array<uint8_t, 6>;

// Callback на приём ESP-NOW пакета.
using EspNowRxCallback = std::function<void(const uint8_t* data, size_t len,
                                            const MacAddr& src)>;

class IEspNow {
public:
    virtual ~IEspNow() = default;

    // Инициализировать ESP-NOW. Возвращает true при успехе.
    virtual bool begin() = 0;
    // Деинициализировать.
    virtual void end() = 0;

    // Отправить unicast на указанный MAC. Возвращает true при успехе.
    virtual bool send_mac(const MacAddr& dst, const uint8_t* data, size_t len) = 0;
    // Отправить broadcast. Возвращает true при успехе.
    virtual bool send_broadcast(const uint8_t* data, size_t len) = 0;
    // Установить callback на приём.
    virtual void on_recv(EspNowRxCallback cb) = 0;
    // Установить PMK (мастер-ключ, 16 байт).
    virtual bool set_pmk(const uint8_t* pmk, size_t len) = 0;
    // Установить LMK для пира (локальный ключ, 16 байт).
    virtual bool set_lmk(const MacAddr& peer, const uint8_t* lmk, size_t len) = 0;
    // Добавить пира (unicast destination).
    virtual bool add_peer(const MacAddr& peer, bool encrypt = true) = 0;
    // Удалить пира.
    virtual bool remove_peer(const MacAddr& peer) = 0;
    // Обработать входящие пакеты (неблокирующий опрос).
    virtual void poll() = 0;
};

} // namespace audio21::platform
