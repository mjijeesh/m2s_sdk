# ==============================================================================
# middleware/CMakeLists.txt - Optional LVGL v9 Integration Layer
# ==============================================================================
# Automatically detects `middleware/lvgl` (v9.x, e.g. v9.6.1 via `make lvgl-fetch`
# or copied from an existing checkout). Compiles a per-example `<app>_lvgl`
# static archive with `EXCLUDE_FROM_ALL` using that example's private `config/lv_conf.h`
# so each LVGL app only links the exact fonts and widgets it enables.
# ==============================================================================

set(SDK_LVGL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/lvgl" CACHE INTERNAL "Path to LVGL v9 source tree")

if(SDK_ENABLE_LVGL AND EXISTS "${SDK_LVGL_DIR}/src/lv_init.c")
    set(SDK_LVGL_AVAILABLE TRUE CACHE INTERNAL "LVGL v9 sources available")
    message(STATUS "[SDK] Found LVGL v9 sources at: ${SDK_LVGL_DIR}")
else()
    set(SDK_LVGL_AVAILABLE FALSE CACHE INTERNAL "LVGL v9 sources available")
    message(STATUS "[SDK] LVGL v9 sources not present at middleware/lvgl (run 'make lvgl-fetch' to enable 09..10)")
endif()

function(sdk_target_use_lvgl APP_NAME)
    cmake_parse_arguments(ARG "" "CONFIG_DIR" "" ${ARGN})

    if(NOT SDK_LVGL_AVAILABLE)
        message(FATAL_ERROR "Target '${APP_NAME}' requires middleware/lvgl. Run 'make lvgl-fetch' first.")
    endif()

    if(NOT ARG_CONFIG_DIR)
        set(ARG_CONFIG_DIR "${CMAKE_CURRENT_SOURCE_DIR}/config")
    endif()

    # Collect LVGL v9 C & assembly sources under src/ (skipping ThorVG C++ & non-Cortex-M backends)
    file(GLOB_RECURSE _LV_SRCS CONFIGURE_DEPENDS
        "${SDK_LVGL_DIR}/src/*.c"
        "${SDK_LVGL_DIR}/src/*.S"
    )
    list(FILTER _LV_SRCS EXCLUDE REGEX "/src/libs/(thorvg|svg|gltf|ffmpeg|gstreamer|freetype|rlottie|barcode|qrcode|tiny_ttf|frogfs|lz4|rle|tjpgd|bmp|gif|lodepng|libpng|libjpeg_turbo|libwebp|gstreamer)/")
    list(FILTER _LV_SRCS EXCLUDE REGEX "/src/drivers/")
    list(FILTER _LV_SRCS EXCLUDE REGEX "/src/osal/(lv_pthread|lv_freertos|lv_cmsis_rtos2|lv_rtthread|lv_windows|lv_mqx|lv_SDL2)\\.c$")
    list(FILTER _LV_SRCS EXCLUDE REGEX "/src/draw/(dma2d|dave2d|vg_lite|nema_gfx|nxp|renesas|sdl|opengles|espressif|eve|nanovg|sifli)/")
    list(FILTER _LV_SRCS EXCLUDE REGEX "/helium/")
    list(FILTER _LV_SRCS EXCLUDE REGEX "/neon/")

    if(NOT _LV_SRCS)
        message(FATAL_ERROR "[SDK] No LVGL sources found under ${SDK_LVGL_DIR}/src")
    endif()

    set(_LV_LIB "${APP_NAME}_lvgl")
    add_library(${_LV_LIB} STATIC EXCLUDE_FROM_ALL ${_LV_SRCS})

    target_compile_definitions(${_LV_LIB} PUBLIC
        LV_CONF_INCLUDE_SIMPLE
    )

    # Support both LVGL v9.6+ (`include/lvgl/`) and LVGL v9.0..v9.5 (`lvgl.h` at root)
    target_include_directories(${_LV_LIB} PUBLIC
        "${ARG_CONFIG_DIR}"
        "${SDK_LVGL_DIR}"
        "${SDK_LVGL_DIR}/include"
        "${CMAKE_SOURCE_DIR}/middleware/lvgl_port"
    )

    target_compile_options(${_LV_LIB} PRIVATE -w)
    target_link_libraries(${_LV_LIB} PUBLIC sdk_mcu_flags)

    # Resolve Display & Touch controllers from global DISPLAY_CTRL / TOUCH_CTRL
    if(DISPLAY_CTRL STREQUAL "hx8347d")
        set(_DISP_MOD dev::hx8347d)
        set(_DISP_DEF SDK_LVGL_DISP_HX8347D=1)
        set(_AUTO_TOUCH "xpt2046")
    else()
        set(_DISP_MOD dev::ili9488)
        set(_DISP_DEF SDK_LVGL_DISP_ILI9488=1)
        set(_AUTO_TOUCH "maxtouch")
    endif()

    if(TOUCH_CTRL STREQUAL "auto")
        set(_EFF_TOUCH "${_AUTO_TOUCH}")
    else()
        set(_EFF_TOUCH "${TOUCH_CTRL}")
    endif()

    set(_TOUCH_MOD "")
    set(_TOUCH_DEF "SDK_LVGL_TOUCH_NONE=1")
    if(_EFF_TOUCH STREQUAL "maxtouch")
        set(_TOUCH_MOD dev::maxtouch)
        set(_TOUCH_DEF "SDK_LVGL_TOUCH_MAXTOUCH=1")
    elseif(_EFF_TOUCH STREQUAL "xpt2046")
        set(_TOUCH_MOD dev::xpt2046)
        set(_TOUCH_DEF "SDK_LVGL_TOUCH_XPT2046=1")
    endif()

    target_sources(${APP_NAME} PRIVATE
        "${CMAKE_SOURCE_DIR}/middleware/lvgl_port/lvgl_port.c"
    )

    target_include_directories(${APP_NAME} PRIVATE
        "${ARG_CONFIG_DIR}"
        "${CMAKE_SOURCE_DIR}/middleware/lvgl_port"
    )

    target_compile_definitions(${APP_NAME} PRIVATE
        ${_DISP_DEF}
        ${_TOUCH_DEF}
    )

    target_link_libraries(${APP_NAME} PRIVATE
        ${_LV_LIB}
        ${_DISP_MOD}
        ${_TOUCH_MOD}
        dev::keypad
        dev::bus
    )
endfunction()
