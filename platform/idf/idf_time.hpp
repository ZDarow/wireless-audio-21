// idf_time.hpp — объявление фабрики ITime для ESP-IDF.
// Чистый C++17, без Arduino/IDF в интерфейсе.
#pragma once

#include "wa/platform/i_time.hpp"

namespace audio21::platform::idf {

ITime* create_time();

} // namespace audio21::platform::idf
