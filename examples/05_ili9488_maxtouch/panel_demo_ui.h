#ifndef PANEL_DEMO_UI_H
#define PANEL_DEMO_UI_H

#include <stdint.h>
#include "gfx.h"

void panel_demo_init(const gfx_display_t *disp);
void panel_demo_on_touch(const gfx_display_t *disp, const gfx_touch_t *tp);
void panel_demo_on_second(const gfx_display_t *disp, uint32_t seconds);

#endif /* PANEL_DEMO_UI_H */
