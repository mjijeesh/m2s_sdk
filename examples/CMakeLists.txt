# ==============================================================================
# examples/CMakeLists.txt - Automatic Sorted Discovery (`01` .. `13+`)
# ==============================================================================
file(GLOB _APP_DIRS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} *)
list(SORT _APP_DIRS)
foreach(_app ${_APP_DIRS})
    if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/${_app}"
       AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${_app}/CMakeLists.txt")

        # 1. The UART->DDR2 bootloader itself must be flashed to eNVM (skip in eSRAM / DDR presets)
        if(_app STREQUAL "12_ddr_bootloader")
            if(NOT SDK_MEMORY STREQUAL "envm")
                message(STATUS "[SDK] Skipping ${_app} in '${SDK_MEMORY}' preset (flash bootloader to eNVM)")
                continue()
            endif()

        # 2. Dedicated large DDR-only apps (e.g. 13_lvgl_ddr_*) only build in MEM=ddr preset
        elseif(_app MATCHES "_ddr_")
            if(NOT SDK_MEMORY STREQUAL "ddr")
                message(STATUS "[SDK] Skipping ${_app} in '${SDK_MEMORY}' preset (build with MEM=ddr)")
                continue()
            endif()
        endif()

        # 3. LVGL v9 examples require middleware/lvgl and >= 256 KB memory (envm or ddr)
        if(_app MATCHES "_lvgl_")
            if(NOT SDK_LVGL_AVAILABLE)
                message(STATUS "[SDK] Skipping ${_app} (middleware/lvgl not present — run 'make lvgl-fetch')")
                continue()
            elseif(SDK_MEMORY STREQUAL "esram")
                message(STATUS "[SDK] Skipping ${_app} in 64KB eSRAM preset (use MEM=envm or MEM=ddr)")
                continue()
            endif()
        endif()

        message(STATUS "[SDK] Registered example target: ${_app}")
        add_subdirectory(${_app})
    endif()
endforeach()