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
    ${ROOT}/src/game.c ${ROOT}/src/inventory.c ${ROOT}/src/survival.c ${ROOT}/src/gen_survival.c
    ${ROOT}/src/main.c ${ROOT}/src/server.c ${ROOT}/src/chunk.c
    ${ROOT}/src/world.c ${ROOT}/src/mcbuf.c ${ROOT}/src/gen_data.c ${ROOT}/src/persist.c ${ROOT}/src/edits.c ${ROOT}/src/deflate.c
    net_usb.c usb_descriptors.c persist_flash.c)
target_include_directories(bareskies PRIVATE ${ROOT}/include ${CMAKE_CURRENT_LIST_DIR})
target_compile_definitions(bareskies PRIVATE PLATFORM_PICO)
target_link_libraries(bareskies pico_stdlib pico_unique_id pico_rand hardware_flash tinyusb_device tinyusb_board)
option(BARESKIES_TEST_COMMANDS "Enable destructive development commands for local bot tests" OFF)
if(BARESKIES_TEST_COMMANDS)
    target_compile_definitions(bareskies PRIVATE BARESKIES_TEST_COMMANDS)
endif()
target_compile_options(bareskies PRIVATE -O2 -Wall -Wno-unused-parameter)
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_compile_options(bareskies PRIVATE -fstack-usage)
    # Core 0 has 2 KiB for the entire call chain. Catch large scratch buffers
    # returning to application frames without imposing a limit on SDK code.
    set_source_files_properties(${ROOT}/src/server.c ${ROOT}/src/inventory.c
        ${ROOT}/src/mcbuf.c net_usb.c persist_flash.c
        PROPERTIES COMPILE_OPTIONS "-Werror=stack-usage=256")
endif()
pico_enable_stdio_usb(bareskies 0)
pico_enable_stdio_uart(bareskies 0)
pico_add_extra_outputs(bareskies)

find_program(BARESKIES_SIZE NAMES arm-none-eabi-size HINTS ${PICO_TOOLCHAIN_PATH}/bin)
# Size budget: firmware <= 256 KB flash, gameplay static RAM <= 140 KB
# (reserves ~350 KB flash / ~50 KB RAM for Wi-Fi, >= 40 KB RAM for polish).
add_custom_command(TARGET bareskies POST_BUILD
    COMMAND ${CMAKE_COMMAND} -DSIZE_TOOL=${BARESKIES_SIZE} -DELF=$<TARGET_FILE:bareskies>
            -DFLASH_BUDGET=262144 -DRAM_BUDGET=143360 -P ${CMAKE_CURRENT_LIST_DIR}/check_size.cmake
    VERBATIM)
