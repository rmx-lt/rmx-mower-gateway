cmake_minimum_required(VERSION 3.22)

# Board test of the drivers and the bridge link (rmx-mower-gateway#137). It builds the components of the repo
# without main/, so it does not need the modem bridge or the controllers (#138).
file(GLOB architecture_dirs LIST_DIRECTORIES true
     "${CMAKE_CURRENT_LIST_DIR}/../../components/features/*"
     "${CMAKE_CURRENT_LIST_DIR}/../../components/core/*"
     "${CMAKE_CURRENT_LIST_DIR}/../../components/features/*/impl"
     "${CMAKE_CURRENT_LIST_DIR}/../../components/core/*/impl")
set(EXTRA_COMPONENT_DIRS ${architecture_dirs})
set(SDKCONFIG_DEFAULTS "${CMAKE_CURRENT_LIST_DIR}/../../sdkconfig.defaults" "${CMAKE_CURRENT_LIST_DIR}/sdkconfig.defaults")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
idf_build_set_property(MINIMAL_BUILD ON)
project(board_test)
