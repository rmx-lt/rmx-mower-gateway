idf_component_register(SRCS "src/modem_controller.c"
                       PRIV_REQUIRES modem_control_api autopilot_link_api modem_operation_driver freertos esp_system)
