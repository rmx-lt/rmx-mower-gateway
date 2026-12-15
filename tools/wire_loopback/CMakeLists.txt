cmake_minimum_required(VERSION 3.22)

# The gateway image for the loopback mode of tools/wire_test (rmx-mower-gateway#150): the real components and the real
# main/main.c, with the modem UART in its internal loopback.
set(repo "${CMAKE_CURRENT_LIST_DIR}/../..")
file(GLOB architecture_dirs LIST_DIRECTORIES true
     "${repo}/components/features/*"
     "${repo}/components/core/*"
     "${repo}/components/features/*/impl"
     "${repo}/components/core/*/impl")
set(EXTRA_COMPONENT_DIRS ${architecture_dirs})
set(SDKCONFIG_DEFAULTS "${repo}/sdkconfig.defaults" "${CMAKE_CURRENT_LIST_DIR}/sdkconfig.defaults")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
idf_build_set_property(MINIMAL_BUILD ON)
project(wire_loopback)
