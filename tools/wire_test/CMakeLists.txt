cmake_minimum_required(VERSION 3.22)

# Plays the autopilot on the real wire to the gateway (rmx-mower-gateway#150). Runs on the ESP32-P4 board.
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
idf_build_set_property(MINIMAL_BUILD ON)
project(wire_test)
