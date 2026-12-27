/**
 * @file dashboard_ui.h
 * @brief Modular 2-Page LVGL v9 Dashboard UI (Supports Touch AND SW2/SW3 Focus Navigation).
 */
#ifndef DASHBOARD_UI_H
#define DASHBOARD_UI_H

#include "lvgl.h"

void dashboard_ui_create(int32_t hor_res, int32_t ver_res);
void dashboard_ui_toggle_page(void);

#endif /* DASHBOARD_UI_H */
