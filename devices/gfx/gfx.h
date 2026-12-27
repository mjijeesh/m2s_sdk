#ifndef SDK_DEV_GFX_H
#define SDK_DEV_GFX_H

#include <stdbool.h>
#include <stdint.h>

#define RGB565(r, g, b)   ((uint16_t)((((r) & 0xF8u) << 8) | (((g) & 0xFCu) << 3) | (((b) & 0xF8u) >> 3)))

#define COLOR_BLACK       0x0000u
#define COLOR_WHITE       0xFFFFu
#define COLOR_NAVY_BG     RGB565(14, 20, 28)
#define COLOR_CARD_BG     RGB565(26, 36, 50)
#define COLOR_HEADER_BG   RGB565(2, 132, 199)
#define COLOR_CRIMSON     RGB565(234, 55, 86)
#define COLOR_GREEN       RGB565(34, 197, 94)
#define COLOR_AMBER       RGB565(245, 158, 11)
#define COLOR_CYAN        RGB565(56, 189, 248)
#define COLOR_SLATE       RGB565(148, 163, 184)
#define COLOR_BORDER      RGB565(51, 65, 85)

typedef struct {
    uint16_t    width;
    uint16_t    height;
    const char *title;
    void      (*fill_rect)(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb565);
    void      (*draw_bitmap)(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *rgb565);
} gfx_display_t;

typedef struct {
    uint16_t x;
    uint16_t y;
    bool     pressed;
} gfx_touch_t;

typedef struct {
    int16_t     x;
    int16_t     y;
    int16_t     w;
    int16_t     h;
    uint16_t    fill;
    uint16_t    text_col;
    const char *label;
} gfx_button_t;

void gfx_clear(const gfx_display_t *d, uint16_t color);
void gfx_fill_rect(const gfx_display_t *d, int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
void gfx_rect(const gfx_display_t *d, int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
void gfx_line(const gfx_display_t *d, int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color);
void gfx_fill_circle(const gfx_display_t *d, int16_t cx, int16_t cy, int16_t r, uint16_t color);

void gfx_char(const gfx_display_t *d, int16_t x, int16_t y, char c, uint16_t fg, uint16_t bg, uint8_t scale);
void gfx_text(const gfx_display_t *d, int16_t x, int16_t y, const char *s, uint16_t fg, uint16_t bg, uint8_t scale);
void gfx_int(const gfx_display_t *d, int16_t x, int16_t y, int32_t val, uint16_t fg, uint16_t bg, uint8_t scale);

void gfx_button_draw(const gfx_display_t *d, const gfx_button_t *b, bool active);
bool gfx_button_contains(const gfx_button_t *b, uint16_t px, uint16_t py);

#endif /* SDK_DEV_GFX_H */
