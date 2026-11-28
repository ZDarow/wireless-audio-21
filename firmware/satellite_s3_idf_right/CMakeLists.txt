# SAME as right but AUDIO_SATELLITE_SIDE=1 is set in right/CMakeLists.txt.
cmake_minimum_required(VERSION 3.16)

set(EXTRA_COMPONENT_DIRS ../master_s3_idf/components)

# Профиль платы для генерации board_config.h ( boards/satellite_s3_right.json )
set(BOARD_PROFILE ../../boards/satellite_s3_right.json)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(wireless-audio-satellite-right-idf)

# Глобальное определение для всех компонентов (node_config.hpp требует WA_DEV_ALLOW_DEFAULTS)
idf_build_set_property(COMPILE_DEFINITIONS "WA_DEV_ALLOW_DEFAULTS=1" APPEND)
idf_build_set_property(COMPILE_OPTIONS "-I${CMAKE_CURRENT_SOURCE_DIR}/../../../firmware/common/generated" APPEND)

set(PARTITION_TABLE partitions.csv)
