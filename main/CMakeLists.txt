# main includes only the api headers (DEC-010) and links the components that implement them.
idf_component_register(SRCS "main.c"
                       PRIV_REQUIRES modem_control_api led_api modem_bridge_api
                                     modem_controller led_controller to_modem_buffer modem_channel control_channel)
