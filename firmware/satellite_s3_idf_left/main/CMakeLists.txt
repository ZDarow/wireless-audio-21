idf_component_register(SRCS "main.cpp"
                     INCLUDE_DIRS "."
                     REQUIRES i2s_output dsp_pipeline espnow_transport nvs_config board_config
                             esp_wifi esp_event esp_netif nvs_flash driver log)

target_compile_definitions(${COMPONENT_LIB} PRIVATE GENERATED_CONFIG_H WA_DEV_ALLOW_DEFAULTS=1)
target_include_directories(${COMPONENT_LIB} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../../firmware/common/generated")
