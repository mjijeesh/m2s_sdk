/**
 * @file xpt2046.h
 * @brief XPT2046 SPI1 Resistive Touch Controller Driver (`dev::xpt2046`).
 */
#ifndef SDK_DEV_XPT2046_H
#define SDK_DEV_XPT2046_H

#include "gfx.h"

void xpt2046_init(void);
bool xpt2046_read(gfx_touch_t *out);

#endif /* SDK_DEV_XPT2046_H */
