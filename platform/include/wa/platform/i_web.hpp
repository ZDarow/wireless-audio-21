// i_web.hpp — интерфейс веб-сервера для DI (REST API + SSE).
// Чистый C++17, без Arduino/IDF.
// Поддерживает набор колбэков WebServerCallbacks, аналогичный
// прошивке, но без привязки к платформе.
#pragma once

#include <cstdint>
#include <functional>
#include <string>

namespace audio21::platform {

// Коды ошибок (аналог esp_err_t, но без привязки к IDF).
enum class WaErr : int {
    Ok = 0,
    Fail = -1,
    InvalidArg = -2,
    NotFound = -3,
    NoMem = -4,
    NotSupported = -5,
};

// Callback на HTTP-запрос (путь + тело -> ответ).
using HttpHandler = std::function<std::string(const std::string& path,
                                               const std::string& body)>;

// Колбэки управления аудио (DSP).
struct AudioCallbacks {
    std::function<int(char* buf, size_t bufSize)> getStatus;
    std::function<WaErr(int)> setVolume;
    std::function<int(void)> getVolume;
    std::function<WaErr(bool)> setMute;
    std::function<bool(void)> getMute;
    std::function<WaErr(float, float)> setTone;
    std::function<void(float*, float*)> getTone;
    std::function<WaErr(int, int, int)> setChannelVolumes;
    std::function<void(int*, int*, int*)> getChannelVolumes;
    std::function<WaErr(int)> setCrossoverHz;
    std::function<int(void)> getCrossoverHz;
    std::function<WaErr(const char*, int)> setDelay;
    std::function<int(const char*)> getDelay;
};

// Колбэки Wi-Fi.
struct WifiCallbacks {
    std::function<int(char* buf, size_t bufSize)> wifiScan;
    std::function<WaErr(int)> wifiSetMode;
    std::function<WaErr(const char*)> wifiSetApPassword;
    std::function<WaErr(const char*)> setHostname;
    std::function<int(char* buf, size_t bufSize)> getWifiConfig;
    std::function<WaErr(const char*)> setWifiConfig;
};

// Колбэки сети и диагностики.
struct NetworkCallbacks {
    std::function<int(char* buf, size_t bufSize)> netInternetStatus;
    std::function<WaErr(void)> netInternetCheck;
};

// Колбэки конфигурации.
struct ConfigCallbacks {
    std::function<int(char* buf, size_t bufSize)> configExport;
    std::function<WaErr(const char*)> configImport;
    std::function<int(char* buf, size_t bufSize)> logsGet;
    std::function<int(char* buf, size_t bufSize)> diagnosticsGet;
};

// Колбэки агентов (для внешнего мониторинга/управления).
struct AgentCallbacks {
    std::function<int(char* buf, size_t bufSize)> agentHealth;
    std::function<int(char* buf, size_t bufSize)> agentDiagnostics;
    std::function<int(char* buf, size_t bufSize)> agentPing;
};

// Колбэки системных команд.
struct SystemCallbacks {
    std::function<WaErr(void)> reboot;
    std::function<WaErr(void)> factoryReset;
    std::function<WaErr(const char*)> otaUpdate;
    std::function<WaErr(const uint8_t*, size_t, const char*)> otaUpdateFile;
};

// Колбэки аутентификации.
struct AuthCallbacks {
    std::function<const char*(void)> getCsrfToken;
    std::function<bool(const char*)> validateCsrfToken;
    std::function<int(const char*, const char*, char* tokenOut, size_t tokenOutSize)> login;
    std::function<WaErr(const char*)> logout;
    std::function<WaErr(const char*, const char*)> adminSetup;
};

// Полный набор колбэков веб-сервера.
struct WebServerCallbacks {
    AudioCallbacks audio;
    WifiCallbacks wifi;
    NetworkCallbacks network;
    ConfigCallbacks config;
    AgentCallbacks agent;
    SystemCallbacks system;
    AuthCallbacks auth;
};

class IWeb {
public:
    virtual ~IWeb() = default;

    // Запустить HTTP-сервер на порту. Возвращает true при успехе.
    virtual bool begin(uint16_t port) = 0;
    // Остановить сервер.
    virtual void end() = 0;
    // Зарегистрировать все колбэки веб-сервера.
    virtual void setCallbacks(const WebServerCallbacks& cb) = 0;
    // Зарегистрировать обработчик для пути (низкоуровневый).
    virtual void on(const std::string& path, HttpHandler handler) = 0;
    // Обработать Pending запросы (неблокирующий опрос).
    virtual void poll() = 0;
    // Отправить SSE-сообщение всем клиентам.
    virtual void sseBroadcast(const char* event, const char* data) = 0;
};

} // namespace audio21::platform
