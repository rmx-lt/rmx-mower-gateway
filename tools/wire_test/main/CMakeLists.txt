# The gateway's own frame codec, so that both ends of the wire run the same code.
set(framing "${CMAKE_CURRENT_LIST_DIR}/../../../components/core/autopilot_link/impl/framing/src")
idf_component_register(SRCS "wire_test.c" "${framing}/frame_codec.c"
                       PRIV_INCLUDE_DIRS "${framing}"
                       PRIV_REQUIRES esp_driver_uart esp_timer)
