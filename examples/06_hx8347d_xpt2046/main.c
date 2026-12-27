/**
 * @file main.c
 * @brief Example 06: Bare-Metal HX8347D (240x320) + XPT2046 Touch UI (No LVGL).
 */
#include "board.h"
#include "m2sxxx.h"
#include "system_m2sxxx.h"
#include "hx8347d.h"
#include "xpt2046.h"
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
    board_console_write("\r\n[06_hx8347d_xpt2046] Bare-Metal HX8347D + XPT2046 (No LVGL)\r\n");

    const gfx_display_t *disp = hx8347d_init();
    xpt2046_init();

    panel_demo_init(disp);

    gfx_touch_t tp     = {0};
    uint32_t    t_poll = 0u;
    uint32_t    t_sec  = 0u;
    uint32_t    sec    = 0u;

    while (1) {
        if ((g_ms - t_poll) >= 15u) {
            t_poll = g_ms;
            (void)xpt2046_read(&tp);
            panel_demo_on_touch(disp, &tp);
        }
        if ((g_ms - t_sec) >= 1000u) {
            t_sec += 1000u;
            sec++;
            panel_demo_on_second(disp, sec);
        }
    }
}
