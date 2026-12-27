/**
 * @file maxtouch.h
 * @brief Microchip maXTouch T100 I2C0 Capacitive Touch Controller Driver (`dev::maxtouch`).
 */
#ifndef SDK_DEV_MAXTOUCH_H
#define SDK_DEV_MAXTOUCH_H

#include "gfx.h"

int  maxtouch_init(uint16_t screen_w, uint16_t screen_h);
bool maxtouch_read(gfx_touch_t *out);

#endif /* SDK_DEV_MAXTOUCH_H */
