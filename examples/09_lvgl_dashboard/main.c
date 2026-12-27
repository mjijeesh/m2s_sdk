/**
 * @file main.c
 * @brief Example 09: Modular LVGL v9 Dashboard (Touch + SW2/SW3 Keypad Focus).
 */
#include "board.h"
#include "lvgl_port.h"
#include "dashboard_ui.h"

int main(void)
{
    board_init();
    board_console_write("\r\n[09_lvgl_dashboard] LVGL v9 Interactive Gauge & Controls\r\n"
                        "  Touch: Drag Arc/Slider, Tap Buttons & LED Switches\r\n"
                        "  Keys : SW2 = Next/Prev Focus | SW3 Tap = Activate | SW3 Hold = Switch Page\r\n");

    lv_display_t *disp = lvgl_port_init();
    dashboard_ui_create(LVGL_PORT_HOR_RES, LVGL_PORT_VER_RES);
    lv_refr_now(disp);

    while (1) {
        if (lvgl_port_pop_key() == KEY_EVT_PAGE) {
            dashboard_ui_toggle_page();
        }
        lvgl_port_task_handler();
    }
}
