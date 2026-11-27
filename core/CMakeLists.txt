# core/CMakeLists.txt — библиотека wa_core (чистый C++17, без Arduino/IDF/FreeRTOS).
# Все модули header-only; библиотека INTERFACE — только заголовочные файлы.
cmake_minimum_required(VERSION 3.16)

project(wa_core LANGUAGES CXX VERSION 0.2.1)

add_library(wa_core INTERFACE)

target_include_directories(wa_core INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_compile_features(wa_core INTERFACE cxx_std_17)

# WA_DEV_ALLOW_DEFAULTS позволяет собрать без секретов (для CI/разработки).
# Задаётся внешним образом: -DWA_DEV_ALLOW_DEFAULTS=1

# Экспорт для использования в других проектах (firmware/, apps/).
install(DIRECTORY include/wa DESTINATION include)
install(TARGETS wa_core EXPORT wa_core-targets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)
install(EXPORT wa_core-targets
    NAMESPACE wa_core::
    DESTINATION lib/cmake/wa_core
)
