# The MicroBlocks VM (../../vm) plus Bluepad32's app_main (main.c, from the template).
file(GLOB VM_SRCS "${CMAKE_CURRENT_SOURCE_DIR}/../../vm/*.c" "${CMAKE_CURRENT_SOURCE_DIR}/../../vm/*.cpp")

idf_component_register(SRCS "main.c" "vm_entry.cpp" ${VM_SRCS}
                       INCLUDE_DIRS "." "../../vm"
                       REQUIRES bluepad32 bluepad32_arduino arduino btstack onewire
                                nvs_flash esp_partition spi_flash esp_adc esp_driver_gpio driver esp_timer)

target_compile_definitions(${COMPONENT_LIB} PRIVATE
    GAMEPAD_BP32 MB_NO_WIFI BOARD_HAS_PSRAM MB_USE_PSRAM_OBJECT_STORE)
# The VM is written for the Arduino build (warnings are not errors there)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-error -w)
