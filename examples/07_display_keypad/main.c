/**
 * @file main.c
 * @brief Example 07: Touch-Free SW2 & SW3 Display Navigation (`ili9488` or `hx8347d`).
 */
#include "board.h"
#include "m2sxxx.h"
#include "system_m2sxxx.h"
#include "keypad_nav.h"
#include "keypad_ui.h"

#if defined(USE_CTRL_HX8347D)
#include "hx8347d.h"
#else
#include "ili9488.h"
#endif

static volatile uint32_t g_ms = 0u;

void SysTick_Handler(void)
{
    g_ms++;
    keypad_nav_tick_1ms();
}

int main(void)
{
    board_init();
    keypad_nav_init();
    (void)SysTick_Config(SystemCoreClock / 1000u);

#if defined(USE_CTRL_HX8347D)
    board_console_write("\r\n[07_display_keypad] HX8347D (240x320) + SW2/SW3 Navigation\r\n");
    const gfx_display_t *disp = hx8347d_init();
#else
    board_console_write("\r\n[07_display_keypad] ILI9488 (320x480) + SW2/SW3 Navigation\r\n");
    const gfx_display_t *disp = ili9488_init();
#endif

    board_console_write("  SW2 (GPIO8): Tap = Focus Next | Hold 600ms = Focus Prev\r\n"
                        "  SW3 (GPIO9): Tap = Select/Tog | Hold 600ms = Switch Page\r\n");

    keypad_ui_init(disp);

    while (1) {
        key_nav_event_t evt = keypad_nav_pop();
        if (evt != KEY_EVT_NONE) {
            keypad_ui_on_key(disp, evt);
        }
        keypad_ui_on_tick(disp, g_ms);
    }
}
