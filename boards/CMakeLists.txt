if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${SDK_BOARD}/CMakeLists.txt")
    message(FATAL_ERROR "Board '${SDK_BOARD}' not found under boards/.")
endif()

add_library(sdk_board_config INTERFACE)
add_library(sdk::board_config ALIAS sdk_board_config)

target_include_directories(sdk_board_config INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

set(_STARTUP_ASM "${CMAKE_SOURCE_DIR}/drivers/CMSIS/startup_gcc/startup_m2sxxx.S")
set(_NEWLIB_STUB "${CMAKE_SOURCE_DIR}/drivers/CMSIS/startup_gcc/newlib_stubs.c")
set_source_files_properties("${_STARTUP_ASM}" PROPERTIES LANGUAGE ASM)

add_library(sdk_board OBJECT
    "${_STARTUP_ASM}"
    "${_NEWLIB_STUB}"
)
add_library(sdk::board ALIAS sdk_board)

target_link_libraries(sdk_board PUBLIC
    sdk_mcu_flags
    sdk::board_config
    sdk::mss_drivers
)

add_subdirectory(${SDK_BOARD})
