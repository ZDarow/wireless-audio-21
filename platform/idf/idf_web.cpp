// idf_web.cpp — минимальная реализация IWeb поверх ESP-IDF.
// Может быть расширена на Этапе 5 (интеграция с существующим web_server.h).
#include "wa/platform/i_web.hpp"

#include <string>

namespace audio21::platform::idf {

class IdfWeb : public audio21::platform::IWeb {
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
    return new IdfWeb();
}

} // namespace audio21::platform::idf
