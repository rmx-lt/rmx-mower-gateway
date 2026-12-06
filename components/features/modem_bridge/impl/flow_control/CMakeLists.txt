idf_component_register(SRCS "src/flow_control.c" "src/flow_threshold.c"
                       INCLUDE_DIRS "include"
                       PRIV_INCLUDE_DIRS "src"
                       PRIV_REQUIRES autopilot_link_api freertos)
