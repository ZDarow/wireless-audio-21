# SAME as right but AUDIO_SATELLITE_SIDE=1 is set in right/CMakeLists.txt.
cmake_minimum_required(VERSION 3.16)

set(EXTRA_COMPONENT_DIRS ../master_s3_idf/components)

# Профиль платы для генерации board_config.h ( boards/satellite_s3_right.json )
set(BOARD_PROFILE ../../boards/satellite_s3_right.json)

# Include path для generated_config.h (генерируется из config.env)
idf_build_set_property(COMPILE_OPTIONS "${COMPILE_OPTIONS} -I${CMAKE_CURRENT_LIST_DIR}/../../../firmware/common/generated")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(wireless-audio-satellite-right-idf)

set(PARTITION_TABLE partitions.csv)
