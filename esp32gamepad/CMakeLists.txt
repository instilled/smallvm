# MicroBlocks VM for ESP32 with Bluepad32 5.x (Switch 1 and 2 controllers).
# ESP-IDF 5.5 project; Arduino-ESP32 3.3, Bluepad32 and BTstack are components (see fetch-deps.sh).
cmake_minimum_required(VERSION 3.16)

set(ENV{BTSTACK_ROOT} ${CMAKE_CURRENT_SOURCE_DIR}/deps/btstack)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
include($ENV{BTSTACK_ROOT}/port/esp32/components/btstack/cmake/BTstack_project.cmake)

project(microblocks_esp32gamepad)
