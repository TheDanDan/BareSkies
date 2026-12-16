# Raspberry Pi Pico / Pico W build (RP2040).
#   cmake -S pico -B build_pico -G Ninja && cmake --build build_pico
# Transport: USB link to tools/bridge.py on the host (works on Pico and Pico W).
cmake_minimum_required(VERSION 3.16)

if(NOT PICO_BOARD)
    set(PICO_BOARD pico CACHE STRING "Target board")
endif()
include($ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake)
project(bareskies C CXX ASM)
set(CMAKE_C_STANDARD 11)
pico_sdk_init()

set(ROOT ${CMAKE_CURRENT_LIST_DIR}/..)
add_executable(bareskies
    ${ROOT}/src/inventory.c ${ROOT}/src/survival.c ${ROOT}/src/gen_survival.c
    ${ROOT}/src/main.c ${ROOT}/src/server.c ${ROOT}/src/chunk.c
    ${ROOT}/src/world.c ${ROOT}/src/mcbuf.c ${ROOT}/src/gen_data.c ${ROOT}/src/persist.c ${ROOT}/src/edits.c ${ROOT}/src/deflate.c
    net_usb.c usb_descriptors.c persist_flash.c)
target_include_directories(bareskies PRIVATE ${ROOT}/include ${CMAKE_CURRENT_LIST_DIR})
target_compile_definitions(bareskies PRIVATE PLATFORM_PICO)
target_link_libraries(bareskies pico_stdlib pico_unique_id hardware_flash tinyusb_device tinyusb_board)
target_compile_options(bareskies PRIVATE -O2 -Wall -Wno-unused-parameter)
pico_enable_stdio_usb(bareskies 0)
pico_enable_stdio_uart(bareskies 0)
pico_add_extra_outputs(bareskies)
