// arduino_nvs.cpp — реализация INvs поверх Arduino Preferences (NVS).
#include "wa/platform/i_nvs.hpp"

#include <Arduino.h>
#include <Preferences.h>
#include <vector>

namespace audio21::platform::arduino {

class ArduinoNvs : public audio21::platform::INvs {
public:
    ArduinoNvs() : m_prefs(new Preferences()) {}

    ~ArduinoNvs() override {
        if (m_prefs) {
            m_prefs->end();
            delete m_prefs;
        }
    }

    bool get(const std::string& key, std::vector<uint8_t>& value) override {
        if (!m_prefs || !m_prefs->begin("audio21", true)) return false;
        size_t len = m_prefs->getBytesLength(key.c_str());
        if (len == 0) {
            m_prefs->end();
            return false;
        }
        value.resize(len);
        bool ok = m_prefs->getBytes(key.c_str(), value.data(), len);
        m_prefs->end();
        return ok;
    }

    bool set(const std::string& key,
             const std::vector<uint8_t>& value) override {
        if (!m_prefs || !m_prefs->begin("audio21", false)) return false;
        bool ok = m_prefs->putBytes(key.c_str(), value.data(), value.size());
        m_prefs->end();
        return ok;
    }

    bool remove(const std::string& key) override {
        if (!m_prefs || !m_prefs->begin("audio21", false)) return false;
        bool ok = m_prefs->remove(key.c_str());
        m_prefs->end();
        return ok;
    }

    bool exists(const std::string& key) override {
        if (!m_prefs || !m_prefs->begin("audio21", true)) return false;
        bool ok = m_prefs->isKey(key.c_str());
        m_prefs->end();
        return ok;
    }

    bool clear() override {
        if (!m_prefs || !m_prefs->begin("audio21", false)) return false;
        bool ok = m_prefs->clear();
        m_prefs->end();
        return ok;
    }

private:
    Preferences* m_prefs;
};

audio21::platform::INvs* create_nvs() {
    return new ArduinoNvs();
}

} // namespace audio21::platform::arduino
