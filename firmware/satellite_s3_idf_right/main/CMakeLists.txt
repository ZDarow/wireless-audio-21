idf_component_register(SRCS "main.cpp"
                     INCLUDE_DIRS "."
                                  "../../../firmware/common/generated"
                     REQUIRES i2s_output dsp_pipeline espnow_transport nvs_config board_config
                             esp_wifi esp_event esp_netif nvs_flash driver log)
