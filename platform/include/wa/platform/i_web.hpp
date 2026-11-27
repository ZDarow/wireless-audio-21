// i_web.hpp — минимальный интерфейс веб-сервера для DI.
// Чистый C++17, без Arduino/IDF.
// Может быть расширен на Этапе 5.
#pragma once

#include <cstdint>
#include <functional>
#include <string>

namespace audio21::platform {

// Callback на HTTP-запрос.
using HttpHandler = std::function<std::string(const std::string& path,
                                               const std::string& body)>;

class IWeb {
public:
    virtual ~IWeb() = default;

    // Запустить HTTP-сервер на порту. Возвращает true при успехе.
    virtual bool begin(uint16_t port) = 0;
    // Остановить сервер.
    virtual void end() = 0;
    // Зарегистрировать обработчик для пути.
    virtual void on(const std::string& path, HttpHandler handler) = 0;
    // Обработать Pending запросы (неблокирующий опрос).
    virtual void poll() = 0;
};

} // namespace audio21::platform
