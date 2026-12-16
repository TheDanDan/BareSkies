# PC build (development). For the Pico, see pico/CMakeLists.txt.
cmake_minimum_required(VERSION 3.16)
project(bareskies C)
set(CMAKE_C_STANDARD 11)

set(CORE_SOURCES src/main.c src/server.c src/chunk.c src/world.c src/mcbuf.c src/gen_data.c src/persist.c)

add_executable(bareskies ${CORE_SOURCES} src/net_sock.c)
target_include_directories(bareskies PRIVATE include)
target_compile_definitions(bareskies PRIVATE PLATFORM_PC)
if(WIN32)
    target_link_libraries(bareskies ws2_32)
else()
    target_link_libraries(bareskies m)
endif()
target_compile_options(bareskies PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wno-unused-parameter>)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(bareskies_tests tests/test_core.c src/mcbuf.c src/world.c src/gen_data.c)
    target_include_directories(bareskies_tests PRIVATE include)
    target_compile_definitions(bareskies_tests PRIVATE PLATFORM_PC)
    add_test(NAME bareskies_core COMMAND bareskies_tests "${CMAKE_CURRENT_SOURCE_DIR}/tests/vectors.txt")
endif()
