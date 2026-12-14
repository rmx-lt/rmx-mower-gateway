idf_component_register(SRCS "src/framing.c" "src/frame_codec.c"
                       INCLUDE_DIRS "include"
                       PRIV_INCLUDE_DIRS "src"
                       PRIV_REQUIRES autopilot_link_api esp_driver_uart freertos esp_system)
