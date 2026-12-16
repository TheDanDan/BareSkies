# Fails the build if the firmware exceeds its budget (keeps headroom for Wi-Fi + polish).
execute_process(COMMAND ${SIZE_TOOL} ${ELF} OUTPUT_VARIABLE out)
string(REGEX MATCH "\n *([0-9]+)[ \t]+([0-9]+)[ \t]+([0-9]+)" _ "${out}")
set(text ${CMAKE_MATCH_1})
math(EXPR ram "${CMAKE_MATCH_2} + ${CMAKE_MATCH_3}")
message(STATUS "BareSkies size: flash ${text} B (budget ${FLASH_BUDGET}), static RAM ${ram} B (budget ${RAM_BUDGET})")
if(text GREATER FLASH_BUDGET OR ram GREATER RAM_BUDGET)
    message(FATAL_ERROR "Firmware over budget")
endif()
