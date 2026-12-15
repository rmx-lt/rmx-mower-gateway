idf_component_register(SRCS "board_test.c"
                       PRIV_REQUIRES autopilot_link_api framing modem_channel control_channel modem_data_driver
                                     modem_operation_driver led_driver flow_control to_autopilot_buffer
                                     esp_driver_gpio esp_driver_uart esp_system)
