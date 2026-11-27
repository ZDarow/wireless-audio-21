// i_nvs.hpp — интерфейс ключ-значение хранилища (NVS/Preferences).
// Чистый C++17, без Arduino/IDF.
#pragma once

#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>

namespace audio21::platform {

class INvs {
public:
    virtual ~INvs() = default;

    // Получить значение по ключу. Возвращает true если ключ найден.
    virtual bool get(const std::string& key, std::vector<uint8_t>& value) = 0;
    // Сохранить значение по ключу. Возвращает true при успехе.
    virtual bool set(const std::string& key, const std::vector<uint8_t>& value) = 0;
    // Удалить ключ. Возвращает true при успехе.
    virtual bool remove(const std::string& key) = 0;
    // Проверить существование ключа.
    virtual bool exists(const std::string& key) = 0;
    // Очистить всё хранилище.
    virtual bool clear() = 0;
};

} // namespace audio21::platform
