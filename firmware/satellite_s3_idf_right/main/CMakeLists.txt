idf_component_register(SRCS "main.cpp"
                     INCLUDE_DIRS "."
                                  "${CMAKE_CURRENT_SOURCE_DIR}/../../../firmware/common/generated"
                                  "../../../core/include"
                     REQUIRES i2s_output dsp_pipeline espnow_transport nvs_config board_config
                            esp_wifi esp_event esp_netif nvs_flash log esp_driver_uart)

target_compile_definitions(${COMPONENT_LIB} PRIVATE GENERATED_CONFIG_H AUDIO_SATELLITE_SIDE=1)
