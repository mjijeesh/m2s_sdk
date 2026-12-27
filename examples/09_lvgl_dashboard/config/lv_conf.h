/**
 * @file lv_conf.h
 * Per-application LVGL v9.6+ configuration for `09_lvgl_dashboard`.
 * Enables Arc, Bar, Button, Switch, Slider, and Label with Montserrat 14 & 20,
 * fitting comfortably inside M2S025 256 KB eNVM (~195 KB) and 64 KB eSRAM.
 */
#if 1
#ifndef LV_CONF_H
#define LV_CONF_H

#define LV_USE_STDLIB_MALLOC            LV_STDLIB_BUILTIN
#define LV_USE_STDLIB_STRING            LV_STDLIB_BUILTIN
#define LV_USE_STDLIB_SPRINTF           LV_STDLIB_BUILTIN

#if LV_USE_STDLIB_MALLOC == LV_STDLIB_BUILTIN
    #define LV_MEM_SIZE                 28672
    #define LV_MEM_ADR                  0x0
#endif

#define LV_USE_OS                       LV_OS_NONE
#define LV_COLOR_FORMAT_DEFAULT         LV_COLOR_FORMAT_RGB565
#define LV_DEF_REFR_PERIOD              30
#define LV_DPI_DEF                      130

#define LV_DRAW_BUF_STRIDE_ALIGN        1
#define LV_DRAW_BUF_ALIGN               4

#define LV_USE_DRAW_SW                  1
#if LV_USE_DRAW_SW
    #define LV_DRAW_SW_SUPPORT_RGB565               1
    #define LV_DRAW_SW_SUPPORT_RGB565_SWAPPED       0
    #define LV_DRAW_SW_SUPPORT_RGB565A8             0
    #define LV_DRAW_SW_SUPPORT_RGB888               0
    #define LV_DRAW_SW_SUPPORT_XRGB8888             0
    #define LV_DRAW_SW_SUPPORT_ARGB8888             0
    #define LV_DRAW_SW_SUPPORT_ARGB8888_PREMULTIPLIED 0
    #define LV_DRAW_SW_SUPPORT_L8                   0
    #define LV_DRAW_SW_SUPPORT_AL88                 0
    #define LV_DRAW_SW_SUPPORT_A8                   0
    #define LV_DRAW_SW_SUPPORT_I1                   0
    #define LV_DRAW_SW_COMPLEX                      1
#endif

#define LV_OBJ_STYLE_CACHE              1
#define LV_USE_LOG                      0
#define LV_USE_ASSERT_NULL              0
#define LV_USE_ASSERT_MALLOC            0
#define LV_USE_CHECK_ARG                0

#define LV_USE_THEME_DEFAULT            1
#if LV_USE_THEME_DEFAULT
    #define LV_THEME_DEFAULT_DARK       1
    #define LV_THEME_DEFAULT_GROW       0
    #define LV_THEME_DEFAULT_TRANSITION_TIME 60
#endif
#define LV_USE_THEME_SIMPLE             0
#define LV_USE_FLEX                     1
#define LV_USE_GRID                     0

#define LV_FONT_MONTSERRAT_14           1
#define LV_FONT_MONTSERRAT_20           1
#define LV_FONT_DEFAULT                 &lv_font_montserrat_14

#define LV_USE_3DTEXTURE                0
#define LV_USE_ANIMIMG                  0
#define LV_USE_ARC                      1
#define LV_USE_ARCLABEL                 0
#define LV_USE_BAR                      1
#define LV_USE_BUTTON                   1
#define LV_USE_BUTTONMATRIX             0
#define LV_USE_CALENDAR                 0
#define LV_USE_CANVAS                   0
#define LV_USE_CHART                    0
#define LV_USE_CHECKBOX                 0
#define LV_USE_DROPDOWN                 0
#define LV_USE_IMAGE                    0
#define LV_USE_IMAGEBUTTON              0
#define LV_USE_KEYBOARD                 0
#define LV_USE_LABEL                    1
#define LV_USE_LED                      0
#define LV_USE_LINE                     0
#define LV_USE_LIST                     0
#define LV_USE_MENU                     0
#define LV_USE_MSGBOX                   0
#define LV_USE_ROLLER                   0
#define LV_USE_SCALE                    0
#define LV_USE_SLIDER                   1
#define LV_USE_SPAN                     0
#define LV_USE_SPINBOX                  0
#define LV_USE_SPINNER                  0
#define LV_USE_SWITCH                   1
#define LV_USE_TABLE                    0
#define LV_USE_TABVIEW                  0
#define LV_USE_TEXTAREA                 0
#define LV_USE_TILEVIEW                 0
#define LV_USE_LOTTIE                   0
#define LV_USE_WIN                      0

/* Disable unused LVGL v9 others/extras to save M2S025 eNVM space */
#define LV_USE_OBSERVER                 0
#define LV_USE_SNAPSHOT                 0
#define LV_USE_SYSMON                   0
#define LV_USE_PROFILER                 0
#define LV_USE_MONKEY                   0
#define LV_USE_GRIDNAV                  0
#define LV_USE_FRAGMENT                 0
#define LV_USE_IMGFONT                  0
#define LV_USE_IME_PINYIN               0
#define LV_USE_FILE_EXPLORER            0
#define LV_USE_TRANSLATION              0
#define LV_USE_XML                      0

#define LV_ATTRIBUTE_MEM_ALIGN          __attribute__((aligned(4)))
#define LV_BUILD_EXAMPLES               0
#define LV_BUILD_DEMOS                  0

#endif /* LV_CONF_H */
#endif
