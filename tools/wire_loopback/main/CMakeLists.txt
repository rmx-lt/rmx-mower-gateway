# The real main/main.c, with its app_main renamed so that wire_loopback.c can call it first.
set(gateway_main "${CMAKE_CURRENT_LIST_DIR}/../../../main/main.c")
idf_component_register(SRCS "wire_loopback.c" "${gateway_main}"
                       PRIV_REQUIRES modem_control_api autopilot_link_api led_api modem_bridge_api
                                     modem_controller led_controller to_modem_buffer modem_channel control_channel framing
                                     esp_driver_gpio esp_driver_uart)
set_source_files_properties("${gateway_main}" PROPERTIES COMPILE_DEFINITIONS "app_main=gateway_app_main")
