// mock_nvs.hpp — мок INvs для хост-тестов.
// Чистый C++17, без Arduino/IDF.
#pragma once

#include "wa/platform/i_nvs.hpp"

#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace audio21::platform::host {

class MockNvs : public INvs {
public:
    bool get(const std::string& key, std::vector<uint8_t>& value) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_store.find(key);
        if (it == m_store.end()) return false;
        value = it->second;
        return true;
    }

    bool set(const std::string& key,
             const std::vector<uint8_t>& value) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_store[key] = value;
        return true;
    }

    bool remove(const std::string& key) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_store.erase(key) > 0;
    }

    bool exists(const std::string& key) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_store.count(key) > 0;
    }

    bool clear() override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_store.clear();
        return true;
    }

    size_t size() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_store.size();
    }

private:
    mutable std::mutex m_mutex;
    std::map<std::string, std::vector<uint8_t>> m_store;
};

} // namespace audio21::platform::host
