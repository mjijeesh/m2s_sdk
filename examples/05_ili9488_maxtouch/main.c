/**
 * @file main.c
 * @brief Example 05: Bare-Metal ILI9488 (320x480) + maXTouch Touch UI (No LVGL).
 */
#include "board.h"
#include "m2sxxx.h"
#include "system_m2sxxx.h"
#include "ili9488.h"
#include "maxtouch.h"
#include "panel_demo_ui.h"

static volatile uint32_t g_ms = 0u;

void SysTick_Handler(void)
{
    g_ms++;
}

int main(void)
{
    board_init();
    (void)SysTick_Config(SystemCoreClock / 1000u);
    board_console_write("\r\n[05_ili9488_maxtouch] Bare-Metal ILI9488 + maXTouch (No LVGL)\r\n");

    const gfx_display_t *disp = ili9488_init();
    (void)maxtouch_init(disp->width, disp->height);

    panel_demo_init(disp);

    gfx_touch_t tp      = {0};
    uint32_t    t_sec   = 0u;
    uint32_t    seconds = 0u;

    while (1) {
        if (maxtouch_read(&tp)) {
            panel_demo_on_touch(disp, &tp);
        }
        if ((g_ms - t_sec) >= 1000u) {
            t_sec += 1000u;
            seconds++;
            panel_demo_on_second(disp, seconds);
        }
    }
}
