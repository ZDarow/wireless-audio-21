idf_component_register(SRCS "main.cpp"
                       "master_app.cpp"
                       "console_handler.cpp"
                       "audio_pipeline.cpp"
                       "wifi_manager.cpp"
                       "nvs_manager.cpp"
    INCLUDE_DIRS "."
                 "../../../core/include"
                 "../../../platform"
                 "../../../platform/include"
                 "../components/i2s_output/include"
                 "../../../firmware/common"
                 "../../../firmware/common/generated"
                 "../../../firmware/common/transport"
                 "../../../firmware/common/audio"
                 "../../../firmware/common/util"
    PRIV_REQUIRES esp_wifi esp_netif esp_http_server esp_https_ota app_update cjson lwip nvs_flash nvs_config espnow_transport i2s_output udp_audio web_server dns_captive mdns_raw ota_update esp_driver_uart)

target_compile_definitions(${COMPONENT_LIB} PRIVATE GENERATED_CONFIG_H WA_DEV_ALLOW_DEFAULTS=1)