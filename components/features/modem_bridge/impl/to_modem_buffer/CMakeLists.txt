idf_component_register(SRCS "src/to_modem_buffer.c"
                       PRIV_REQUIRES modem_bridge_api autopilot_link_api modem_data_driver flow_control to_autopilot_buffer
                                     freertos esp_system)
