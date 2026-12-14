idf_component_register(SRCS "board_test.c"
                       PRIV_INCLUDE_DIRS "../../../main" # tasks_config.h: the task numbers of main
                       PRIV_REQUIRES autopilot_link_api framing modem_channel modem_data_driver
                                     modem_operation_driver led_driver esp_driver_uart esp_system)
