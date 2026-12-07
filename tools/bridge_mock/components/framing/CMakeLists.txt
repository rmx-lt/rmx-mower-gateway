# The fake framing of the board check (rmx-mower-gateway#140): the real header framing.h, a fake body, no UART.
idf_component_register(SRCS "src/fake_framing.c"
                       INCLUDE_DIRS "include" "../../../../components/core/autopilot_link/impl/framing/include"
                       PRIV_REQUIRES freertos)
