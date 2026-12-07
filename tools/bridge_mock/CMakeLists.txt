cmake_minimum_required(VERSION 3.22)

# Board check of the gateway with a mocked autopilot (rmx-mower-gateway#140). It builds the real components and the
# real main/main.c, but replaces the component `framing` with the fake in components/framing: the real one is left
# out of the search below, so only the fake has that name.
set(repo "${CMAKE_CURRENT_LIST_DIR}/../..")
file(GLOB architecture_dirs LIST_DIRECTORIES true
     "${repo}/components/features/*"
     "${repo}/components/core/*"
     "${repo}/components/features/*/impl"
     "${repo}/components/core/*/impl/*")
list(FILTER architecture_dirs EXCLUDE REGEX "/impl/framing$")
set(EXTRA_COMPONENT_DIRS ${architecture_dirs}) # components/ of this folder (the fake) is searched by default
set(SDKCONFIG_DEFAULTS "${repo}/sdkconfig.defaults" "${CMAKE_CURRENT_LIST_DIR}/sdkconfig.defaults")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
idf_build_set_property(MINIMAL_BUILD ON)
project(bridge_mock)
