// idf_nvs.cpp — реализация INvs поверх ESP-IDF NVS (nvs_flash/nvs.h).
#include "wa/platform/i_nvs.hpp"

#include "nvs.h"
#include "nvs_flash.h"
#include <vector>

namespace audio21::platform::idf {

class IdfNvs : public audio21::platform::INvs {
public:
    IdfNvs() : m_handle(0), m_opened(false) {}

    ~IdfNvs() override {
        if (m_opened) nvs_close(m_handle);
    }

    bool ensure_open(bool write) {
        if (m_opened) return true;
        esp_err_t err = nvs_open("audio21",
                                 write ? NVS_READWRITE : NVS_READONLY,
                                 &m_handle);
        if (err != ESP_OK) return false;
        m_opened = true;
        return true;
    }

    bool get(const std::string& key, std::vector<uint8_t>& value) override {
        if (!ensure_open(false)) return false;
        size_t len = 0;
        esp_err_t err = nvs_get_blob(m_handle, key.c_str(), nullptr, &len);
        if (err != ESP_OK) return false;
        value.resize(len);
        err = nvs_get_blob(m_handle, key.c_str(), value.data(), &len);
        return err == ESP_OK;
    }

    bool set(const std::string& key,
             const std::vector<uint8_t>& value) override {
        if (!ensure_open(true)) return false;
        esp_err_t err = nvs_set_blob(m_handle, key.c_str(), value.data(),
                                     value.size());
        if (err != ESP_OK) return false;
        return nvs_commit(m_handle) == ESP_OK;
    }

    bool remove(const std::string& key) override {
        if (!ensure_open(true)) return false;
        esp_err_t err = nvs_erase_key(m_handle, key.c_str());
        if (err != ESP_OK) return false;
        return nvs_commit(m_handle) == ESP_OK;
    }

    bool exists(const std::string& key) override {
        if (!ensure_open(false)) return false;
        size_t len = 0;
        return nvs_get_blob(m_handle, key.c_str(), nullptr, &len) == ESP_OK;
    }

    bool clear() override {
        if (!ensure_open(true)) return false;
        esp_err_t err = nvs_erase_all(m_handle);
        if (err != ESP_OK) return false;
        return nvs_commit(m_handle) == ESP_OK;
    }

private:
    nvs_handle m_handle;
    bool m_opened;
};

audio21::platform::INvs* create_nvs() {
    return new IdfNvs();
}

} // namespace audio21::platform::idf
