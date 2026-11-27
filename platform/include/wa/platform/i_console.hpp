// i_console.hpp — интерфейс serial-консоли для управления прошивкой.
// Чистый C++17, без Arduino/IDF.
// Команды: status, delay <ms>, volume <0-100>, mute <on|off>,
//          crossover <Hz>, tone <bass> <treble>, help.
// Реализуется поверх platform/arduino/ (Serial) и platform/idf/ (UART).
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace audio21::platform {

// Результат выполнения команды.
struct ConsoleResult {
    bool ok = false;          // команда распознана и выполнена
    std::string output;       // текст для вывода пользователю
};

// Callback на введённую команду.
using ConsoleCommandHandler = std::function<ConsoleResult(const std::vector<std::string>& args)>;

class IConsole {
public:
    virtual ~IConsole() = default;

    // Запустить консоль на указанном UART-порту (baudrate).
    virtual bool begin(uint32_t baudrate) = 0;
    // Остановить консоль.
    virtual void end() = 0;
    // Зарегистрировать обработчик команды по имени.
    virtual void on(const std::string& name, ConsoleCommandHandler handler) = 0;
    // Обработать Pending ввод (неблокирующий опрос Serial).
    virtual void poll() = 0;
};

} // namespace audio21::platform
