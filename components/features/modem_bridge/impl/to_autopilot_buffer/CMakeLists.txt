idf_component_register(SRCS "src/to_autopilot_buffer.c"
                       INCLUDE_DIRS "include"
                       PRIV_REQUIRES autopilot_link_api modem_data_driver freertos esp_system)
