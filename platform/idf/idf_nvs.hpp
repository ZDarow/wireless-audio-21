// idf_nvs.hpp — объявление фабрики INvs для ESP-IDF.
// Чистый C++17, без Arduino/IDF в интерфейсе.
#pragma once

#include "wa/platform/i_nvs.hpp"

namespace audio21::platform::idf {

INvs* create_nvs();

} // namespace audio21::platform::idf
