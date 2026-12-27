#ifndef KEYPAD_UI_H
#define KEYPAD_UI_H

#include <stdint.h>
#include "gfx.h"
#include "keypad_nav.h"

void keypad_ui_init(const gfx_display_t *disp);
void keypad_ui_on_key(const gfx_display_t *disp, key_nav_event_t evt);
void keypad_ui_on_tick(const gfx_display_t *disp, uint32_t ms_now);

#endif /* KEYPAD_UI_H */
