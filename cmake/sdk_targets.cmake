# ==============================================================================
# cmake/sdk_targets.cmake - Modular Device & Example Target Builders
# ==============================================================================

find_program(OPENOCD_EXE openocd
    HINTS
        "$ENV{OPENOCD_BIN}"
        "C:/Microchip/SoftConsole-v2021.1/openocd/bin"
        "C:/Microchip/SoftConsole-v2022.2-RISC-V-747/openocd/bin"
)

function(sdk_add_device DEV_NAME)
    cmake_parse_arguments(ARG "" "" "SRCS;INCS;DEPS;DEFS" ${ARGN})

    add_library(dev_${DEV_NAME} STATIC EXCLUDE_FROM_ALL
        ${ARG_SRCS}
    )
    add_library(dev::${DEV_NAME} ALIAS dev_${DEV_NAME})

    if(ARG_INCS)
        target_include_directories(dev_${DEV_NAME} PUBLIC ${ARG_INCS})
    else()
        target_include_directories(dev_${DEV_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
    endif()

    if(ARG_DEFS)
        target_compile_definitions(dev_${DEV_NAME} PUBLIC ${ARG_DEFS})
    endif()

    target_link_libraries(dev_${DEV_NAME} PUBLIC
        sdk_mcu_flags
        sdk::board_config
        sdk::mss_drivers
        ${ARG_DEPS}
    )
endfunction()

function(sdk_add_example APP_NAME)
    cmake_parse_arguments(ARG "" "" "SRCS;DEVICES;INCS" ${ARGN})

    add_executable(${APP_NAME} ${ARG_SRCS})
    set_target_properties(${APP_NAME} PROPERTIES SUFFIX ".elf")

    if(ARG_INCS)
        target_include_directories(${APP_NAME} PRIVATE ${ARG_INCS})
    else()
        target_include_directories(${APP_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    endif()

    target_link_libraries(${APP_NAME} PRIVATE
        sdk_mcu_flags
        sdk::board
        sdk::mss_drivers
        ${ARG_DEVICES}
    )

    target_link_options(${APP_NAME} PRIVATE
        -Wl,-Map=$<TARGET_FILE_DIR:${APP_NAME}>/${APP_NAME}.map
    )

    set(_BIN "$<TARGET_FILE_DIR:${APP_NAME}>/${APP_NAME}.bin")
    set(_HEX "$<TARGET_FILE_DIR:${APP_NAME}>/${APP_NAME}.hex")
    set(_LST "$<TARGET_FILE_DIR:${APP_NAME}>/${APP_NAME}.lst")

    add_custom_command(TARGET ${APP_NAME} POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${APP_NAME}> "${_BIN}"
        COMMAND ${CMAKE_OBJCOPY} -O ihex   $<TARGET_FILE:${APP_NAME}> "${_HEX}"
        COMMAND ${CMAKE_OBJDUMP} -S -d $<TARGET_FILE:${APP_NAME}> > "${_LST}"
        COMMAND ${CMAKE_SIZE} --format=berkeley $<TARGET_FILE:${APP_NAME}>
        COMMENT "[${APP_NAME}] Generating .bin, .hex, .lst and size summary"
        VERBATIM
    )

    if(OPENOCD_EXE AND SDK_MEMORY STREQUAL "envm")
        add_custom_target(flash-${APP_NAME}
            DEPENDS ${APP_NAME}
            COMMAND ${OPENOCD_EXE}
                    -c "set DEVICE ${SDK_OPENOCD_DEVICE}"
                    -f "board/microsemi-cortex-m3.cfg"
                    -c "init"
                    -c "reset halt"
                    -c "flash write_image erase ${_BIN} 0x60000000 bin"
                    -c "verify_image ${_BIN} 0x60000000 bin"
                    -c "reset run"
                    -c "shutdown"
            COMMENT "Flashing ${APP_NAME}.bin to ${SDK_OPENOCD_DEVICE} eNVM (0x60000000)"
            USES_TERMINAL
            VERBATIM
        )
    endif()
endfunction()
