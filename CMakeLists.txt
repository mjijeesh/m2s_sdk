cmake_minimum_required(VERSION 3.21)
project(sf2_modular_sdk LANGUAGES C ASM)

set(SDK_BOARD    "m2s025_creative" CACHE STRING "Target board folder under boards/")
set(SDK_MEMORY   "esram"           CACHE STRING "Memory target: esram or envm")
set(DISPLAY_CTRL "ili9488"         CACHE STRING "Default display controller for multi-display apps: ili9488 or hx8347d")
set(TOUCH_CTRL   "auto"            CACHE STRING "Touch controller for LVGL apps: auto, maxtouch, xpt2046, or none")
option(SDK_ENABLE_LVGL "Enable LVGL v9 middleware & LVGL examples (auto-skips if middleware/lvgl is absent)" ON)
option(SDK_ENABLE_MDDR "Force MSS_SYS_MDDR_CONFIG_BY_CORTEX=1 when not already enabled in exported sys_config.h" OFF)

set_property(CACHE SDK_MEMORY PROPERTY STRINGS esram envm ddr)
set_property(CACHE DISPLAY_CTRL PROPERTY STRINGS ili9488 hx8347d)
set_property(CACHE TOUCH_CTRL   PROPERTY STRINGS auto maxtouch xpt2046 none)

# 1. Shared Cortex-M3 Compiler & Linker Interface (xPack GCC 14/15+ & SoftConsole GCC 9+ compatible)
add_library(sdk_mcu_flags INTERFACE)

target_compile_definitions(sdk_mcu_flags INTERFACE
    MSCC_NO_RELATIVE_PATHS
)

if(SDK_ENABLE_MDDR)
    target_compile_definitions(sdk_mcu_flags INTERFACE MSS_SYS_MDDR_CONFIG_BY_CORTEX=1)
endif()

target_compile_options(sdk_mcu_flags INTERFACE
    -mcpu=cortex-m3
    -mthumb
    -mfloat-abi=soft
    -Os
    -g3
    -ffunction-sections
    -fdata-sections
    -Wall
    -Wextra
    -Wno-unused-parameter
    $<$<COMPILE_LANGUAGE:C>:-std=gnu11>
    $<$<COMPILE_LANGUAGE:ASM>:-x assembler-with-cpp>
)

target_link_options(sdk_mcu_flags INTERFACE
    -mcpu=cortex-m3
    -mthumb
    -mfloat-abi=soft
    --specs=nano.specs
    --specs=nosys.specs
    -Wl,--gc-sections
)

# Silence harmless RWX segment warning emitted by modern GNU ld (binutils >= 2.39 in xPack GCC 12+)
if(CMAKE_C_COMPILER_VERSION VERSION_GREATER_EQUAL "12.0")
    target_link_options(sdk_mcu_flags INTERFACE -Wl,--no-warn-rwx-segments)
endif()

# 2. SDK Helper Functions (`sdk_add_device` & `sdk_add_example`)
include(cmake/sdk_targets.cmake)

# 3. Layered Architecture
add_subdirectory(boards)     # Active board pinout, sys_config clocks & linker script
add_subdirectory(drivers)    # Base CMSIS + HAL + MSS silicon drivers
add_subdirectory(devices)    # Auto-discovered controller modules (`dev::<ctrl>`)
add_subdirectory(middleware) # Optional LVGL v9 port bridge (`sdk_target_use_lvgl`)
add_subdirectory(examples)   # Auto-discovered ordered example projects (`01`..`10`)
