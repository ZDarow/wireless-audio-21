# SAME as right but AUDIO_SATELLITE_SIDE=1 is set in right/CMakeLists.txt.
cmake_minimum_required(VERSION 3.16)

set(EXTRA_COMPONENT_DIRS ../master_s3_idf/components)

# Профиль платы для генерации board_config.h ( boards/satellite_s3_right.json )
set(BOARD_PROFILE ../../boards/satellite_s3_right.json)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(wireless-audio-satellite-right-idf)

# Include path для generated_config.h (генерируется из config.env)
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../firmware/common/generated)

set(PARTITION_TABLE partitions.csv)
