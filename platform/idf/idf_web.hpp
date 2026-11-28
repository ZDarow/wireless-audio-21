// idf_web.hpp — объявление фабрики IWeb для ESP-IDF.
// Чистый C++17, без Arduino/IDF в интерфейсе.
#pragma once

#include "wa/platform/i_web.hpp"

namespace audio21::platform::idf {

IWeb* create_web();

} // namespace audio21::platform::idf
