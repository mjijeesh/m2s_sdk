/**
 * @file main.c
 * @brief Example 10: Clean Entry Point for Modular LVGL v9 Speedometer Cluster.
 */
#include "board.h"
#include "lvgl_port.h"
#include "speedometer_ctrl.h"

int main(void)
{
    board_init();
    board_console_write("\r\n[10_lvgl_speedometer] Modular LVGL v9 Speedometer Cluster\r\n"
                        "  Touch: Drag Arc (0..270 km/h), Tap P/R/N/D, Tap Speed (Cruise/Manual)\r\n"
                        "  Keys : SW2 = +15/-15 km/h | SW3 = Cycle Gear / Toggle Cruise\r\n");

    lv_display_t *disp = lvgl_port_init();
    speedometer_ctrl_init();
    lv_refr_now(disp);

    while (1) {
        lvgl_port_task_handler();
    }
}
