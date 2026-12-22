idf_component_register(SRCS "src/control_channel.c" "src/control_message.c"
                       PRIV_REQUIRES autopilot_link_api framing freertos)

# PlatformIO does not run this target: there, platformio.ini runs the same script.
idf_build_get_property(python PYTHON)
add_custom_target(firmware_version
                  COMMAND ${python} "${CMAKE_CURRENT_LIST_DIR}/../../../../../tools/firmware_version.py" "${CMAKE_BINARY_DIR}"
                  BYPRODUCTS "${CMAKE_BINARY_DIR}/firmware_version/firmware_version.h"
                  VERBATIM)
target_include_directories(${COMPONENT_LIB} PRIVATE "${CMAKE_BINARY_DIR}/firmware_version")
add_dependencies(${COMPONENT_LIB} firmware_version)
