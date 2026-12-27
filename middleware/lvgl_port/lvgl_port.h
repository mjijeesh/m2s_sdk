/**
 * @file lvgl_port.h
 * @brief Unified LVGL v9 Port Layer Bridging `dev::ili9488` / `dev::hx8347d`,
 *        `dev::maxtouch` / `dev::xpt2046`, and `dev::keypad` (`SW2` & `SW3`).
 */
#ifndef SDK_LVGL_PORT_H
#define SDK_LVGL_PORT_H

#include <stdbool.h>
#include <stdint.h>
#include "lvgl.h"
#include "keypad_nav.h"

#if defined(SDK_LVGL_DISP_HX8347D)
    #define LVGL_PORT_HOR_RES   240
    #define LVGL_PORT_VER_RES   320
#else
    #define LVGL_PORT_HOR_RES   320
    #define LVGL_PORT_VER_RES   480
#endif

/**
 * @brief Initialize Cortex-M3 1 ms SysTick, LVGL core, selected display controller,
 *        selected touch controller, and SW2/SW3 debounced keypad driver.
 * @return Active `lv_display_t *` handle.
 */
lv_display_t   *lvgl_port_init(void);

/**
 * @brief Bind an `lv_group_t` focus group so `SW2` Short/Long steps `LV_KEY_NEXT`/`PREV`
 *        and `SW3` Short triggers `LV_KEY_ENTER` on standard LVGL widgets automatically.
 *        (Pass `NULL` if the application prefers polling `lvgl_port_pop_key()` directly.)
 */
void            lvgl_port_bind_focus_group(lv_group_t *group);

/**
 * @brief Pop raw `SW2`/`SW3` button events (`KEY_EVT_NEXT`, `PREV`, `SELECT`, `PAGE`).
 *        Note: `KEY_EVT_PAGE` (`SW3` Long Hold) is always queued here even when a
 *        focus group is bound, allowing page/tab switching from anywhere.
 */
key_nav_event_t lvgl_port_pop_key(void);

/** @brief Read latest touch coordinates & press state for telemetry logging. */
bool            lvgl_port_get_touch(int32_t *x, int32_t *y);

/** @brief Run one cooperative LVGL timer + sleep cycle inside `while (1)`. */
void            lvgl_port_task_handler(void);

#endif /* SDK_LVGL_PORT_H */
