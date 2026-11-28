// idf_udp.hpp — объявление фабрики IUdp для ESP-IDF.
// Чистый C++17, без Arduino/IDF в интерфейсе.
#pragma once

#include "wa/platform/i_udp.hpp"

namespace audio21::platform::idf {

IUdp* create_udp();

} // namespace audio21::platform::idf
