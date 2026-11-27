// arduino_web.cpp — минимальная реализация IWeb поверх существующего
// web_server.h (delegation). Может быть расширена на Этапе 5.
#include "wa/platform/i_web.hpp"

#include <string>

namespace audio21::platform::arduino {

class ArduinoWeb : public audio21::platform::IWeb {
public:
    bool begin(uint16_t port) override { return true; }
    void end() override {}
    void on(const std::string& path, HttpHandler handler) override {
        (void)path;
        (void)handler;
    }
    void poll() override {}
};

audio21::platform::IWeb* create_web() {
    return new ArduinoWeb();
}

} // namespace audio21::platform::arduino
