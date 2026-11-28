// idf_espnow.hpp — объявление фабрики IEspNow для ESP-IDF.
// Чистый C++17, без Arduino/IDF в интерфейсе.
#pragma once

#include "wa/platform/i_espnow.hpp"

namespace audio21::platform::idf {

IEspNow* create_espnow();

} // namespace audio21::platform::idf
