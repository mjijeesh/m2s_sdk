set_source_files_properties(
    hal/CortexM3/GNU/hw_reg_access.S
    hal/CortexM3/GNU/hal.S
    PROPERTIES LANGUAGE ASM
)

add_library(sdk_mss_drivers STATIC
    CMSIS/system_m2sxxx.c
    hal/CortexM3/cortex_nvic.c
    hal/CortexM3/GNU/hw_reg_access.S
    hal/CortexM3/GNU/hal.S
    mss/mss_gpio/mss_gpio.c
    mss/mss_uart/mss_uart.c
    mss/mss_spi/mss_spi.c
    mss/mss_hpdma/mss_hpdma.c
    mss/mss_nvm/mss_nvm.c
    mss/mss_sys_services/mss_comblk.c
    mss/mss_sys_services/mss_sys_services.c
)
add_library(sdk::mss_drivers ALIAS sdk_mss_drivers)

target_include_directories(sdk_mss_drivers PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/CMSIS
    ${CMAKE_CURRENT_SOURCE_DIR}/hal
    ${CMAKE_CURRENT_SOURCE_DIR}/hal/CortexM3
    ${CMAKE_CURRENT_SOURCE_DIR}/hal/CortexM3/GNU
    ${CMAKE_CURRENT_SOURCE_DIR}/mss/mss_gpio
    ${CMAKE_CURRENT_SOURCE_DIR}/mss/mss_timer
    ${CMAKE_CURRENT_SOURCE_DIR}/mss/mss_uart
    ${CMAKE_CURRENT_SOURCE_DIR}/mss/mss_spi
    ${CMAKE_CURRENT_SOURCE_DIR}/mss/mss_hpdma
    ${CMAKE_CURRENT_SOURCE_DIR}/mss/mss_nvm
    ${CMAKE_CURRENT_SOURCE_DIR}/mss/mss_sys_services
)

target_link_libraries(sdk_mss_drivers PUBLIC
    sdk_mcu_flags
    sdk::board_config
)
