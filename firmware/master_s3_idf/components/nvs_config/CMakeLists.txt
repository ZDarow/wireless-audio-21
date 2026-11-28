idf_component_register(SRCS "src/nvs_config.cpp"
                     INCLUDE_DIRS "include"
                                  "../../../../core/include"
                     REQUIRES nvs_flash log)
