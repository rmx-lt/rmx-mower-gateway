# The real main/main.c, with its app_main renamed so the check can call it first and then play the autopilot.
set(gateway_main "${CMAKE_CURRENT_LIST_DIR}/../../../main/main.c")
idf_component_register(SRCS "bridge_mock.c" "${gateway_main}"
                       PRIV_INCLUDE_DIRS "../../../main" # tasks_config.h
                       PRIV_REQUIRES modem_control_api led_api modem_bridge_api
                                     modem_controller led_controller to_modem_buffer modem_channel control_channel
                                     framing autopilot_link_api esp_driver_gpio esp_timer)
set_source_files_properties("${gateway_main}" PROPERTIES COMPILE_DEFINITIONS "app_main=gateway_app_main")
