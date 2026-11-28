cmake_minimum_required(VERSION 3.16)

# Профиль платы для генерации board_config.h ( boards/master_s3.json )
set(BOARD_PROFILE ../../boards/master_s3.json)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(wireless-audio-master-idf)

# IDF 6.1 добавляет новые поля в структуры (httpd_ssl_config, esp_https_ota_config и т.д.),
# которые не инициализируются дефолтными макросами. Отключаем ошибку missing-field-initializers.
idf_build_set_property(COMPILE_OPTIONS "-Wno-error=missing-field-initializers" APPEND)

# Разрешаем значения по умолчанию в node_config.h для разработки без реальных учётных данных
idf_build_set_property(COMPILE_DEFINITIONS "WA_DEV_ALLOW_DEFAULTS=1" APPEND)

# Custom partition table для OTA (требует ota_0, ota_1 разделы)
set(PARTITION_TABLE partitions.csv)
