set(SDK_OPENOCD_DEVICE "M2S025" CACHE STRING "OpenOCD device ID" FORCE)

target_sources(sdk_board PRIVATE
    board.c
    drivers_config/sys_config/sys_config.c
)

target_include_directories(sdk_board_config INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers_config
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers_config/sys_config
)

if(SDK_MEMORY STREQUAL "envm")
    set(_LD_FILE "${CMAKE_SOURCE_DIR}/drivers/CMSIS/startup_gcc/debug-in-microsemi-smartfusion2-envm.ld")
elseif(SDK_MEMORY STREQUAL "ddr")
    set(_LD_FILE "${CMAKE_SOURCE_DIR}/cmake/execute-in-smartfusion2-ddr.ld")
else()
    set(_LD_FILE "${CMAKE_SOURCE_DIR}/drivers/CMSIS/startup_gcc/debug-in-microsemi-smartfusion2-esram.ld")
endif()

target_link_options(sdk_board_config INTERFACE
    -T${_LD_FILE}
)


