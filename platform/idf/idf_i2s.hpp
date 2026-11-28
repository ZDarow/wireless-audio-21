// idf_i2s.hpp — объявление фабрики II2s для ESP-IDF.
// Чистый C++17, без Arduino/IDF в интерфейсе.
#pragma once

#include "wa/platform/i_i2s.hpp"

namespace audio21::platform::idf {

II2s* create_i2s();

} // namespace audio21::platform::idf
