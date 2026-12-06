idf_component_register(SRCS "src/led_controller.c"
                       PRIV_REQUIRES led_api autopilot_link_api led_driver)
