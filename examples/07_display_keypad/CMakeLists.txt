# ==============================================================================
# Example 07: Touch-Free SW2 / SW3 Display Navigation (`dev::ili9488` or `dev::hx8347d`)
# ==============================================================================
# Selects display controller via global `-DDISPLAY_CTRL=ili9488` (default) or
# `-DDISPLAY_CTRL=hx8347d` (or `make build APP=07_display_keypad DISPLAY=hx8347d`).
# ==============================================================================
if(DISPLAY_CTRL STREQUAL "hx8347d")
    set(_DISP_DEV dev::hx8347d)
else()
    set(_DISP_DEV dev::ili9488)
endif()

sdk_add_example(07_display_keypad
    SRCS
        main.c
        keypad_ui.c
    DEVICES
        ${_DISP_DEV}
        dev::keypad
)

if(DISPLAY_CTRL STREQUAL "hx8347d")
    target_compile_definitions(07_display_keypad PRIVATE USE_CTRL_HX8347D=1)
endif()
