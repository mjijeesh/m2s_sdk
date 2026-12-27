#include "gfx.h"
#include <stdlib.h>
#include <string.h>

extern const uint8_t g_font8x16[95][16];

void gfx_clear(const gfx_display_t *d, uint16_t color)
{
    if (d != 0 && d->fill_rect != 0) {
        d->fill_rect(0u, 0u, d->width, d->height, color);
    }
}

void gfx_fill_rect(const gfx_display_t *d, int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color)
{
    if (d == 0 || d->fill_rect == 0 || w <= 0 || h <= 0) {
        return;
    }
    if (x < 0) { w = (int16_t)(w + x); x = 0; }
    if (y < 0) { h = (int16_t)(h + y); y = 0; }
    if (x >= (int16_t)d->width || y >= (int16_t)d->height || w <= 0 || h <= 0) {
        return;
    }
    if ((x + w) > (int16_t)d->width)  { w = (int16_t)((int16_t)d->width - x); }
    if ((y + h) > (int16_t)d->height) { h = (int16_t)((int16_t)d->height - y); }

    d->fill_rect((uint16_t)x, (uint16_t)y, (uint16_t)w, (uint16_t)h, color);
}

void gfx_rect(const gfx_display_t *d, int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color)
{
    gfx_fill_rect(d, x, y, w, 1, color);
    gfx_fill_rect(d, x, (int16_t)(y + h - 1), w, 1, color);
    gfx_fill_rect(d, x, y, 1, h, color);
    gfx_fill_rect(d, (int16_t)(x + w - 1), y, 1, h, color);
}

void gfx_line(const gfx_display_t *d, int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color)
{
    int16_t dx  = (int16_t)abs(x1 - x0);
    int16_t sx  = (x0 < x1) ? 1 : -1;
    int16_t dy  = (int16_t)-abs(y1 - y0);
    int16_t sy  = (y0 < y1) ? 1 : -1;
    int16_t err = (int16_t)(dx + dy);

    while (1) {
        gfx_fill_rect(d, x0, y0, 1, 1, color);
        if (x0 == x1 && y0 == y1) {
            break;
        }
        int16_t e2 = (int16_t)(2 * err);
        if (e2 >= dy) { err = (int16_t)(err + dy); x0 = (int16_t)(x0 + sx); }
        if (e2 <= dx) { err = (int16_t)(err + dx); y0 = (int16_t)(y0 + sy); }
    }
}

void gfx_fill_circle(const gfx_display_t *d, int16_t cx, int16_t cy, int16_t r, uint16_t color)
{
    int16_t x = 0;
    int16_t y = r;
    int16_t p = (int16_t)(1 - r);

    gfx_fill_rect(d, (int16_t)(cx - r), cy, (int16_t)(2 * r + 1), 1, color);
    while (x <= y) {
        gfx_fill_rect(d, (int16_t)(cx - x), (int16_t)(cy + y), (int16_t)(2 * x + 1), 1, color);
        gfx_fill_rect(d, (int16_t)(cx - x), (int16_t)(cy - y), (int16_t)(2 * x + 1), 1, color);
        gfx_fill_rect(d, (int16_t)(cx - y), (int16_t)(cy + x), (int16_t)(2 * y + 1), 1, color);
        gfx_fill_rect(d, (int16_t)(cx - y), (int16_t)(cy - x), (int16_t)(2 * y + 1), 1, color);
        x++;
        if (p < 0) {
            p = (int16_t)(p + 2 * x + 1);
        } else {
            y--;
            p = (int16_t)(p + 2 * (x - y) + 1);
        }
    }
}

void gfx_char(const gfx_display_t *d, int16_t x, int16_t y, char c, uint16_t fg, uint16_t bg, uint8_t scale)
{
    if (d == 0 || d->draw_bitmap == 0 || scale == 0u) {
        return;
    }
    if (scale > 3u) {
        scale = 3u;
    }
    if (c < ' ' || c > '~') {
        c = '?';
    }

    uint16_t gw = (uint16_t)(8u * scale);
    uint16_t gh = (uint16_t)(16u * scale);
    if (x < 0 || y < 0 || (x + (int16_t)gw) > (int16_t)d->width || (y + (int16_t)gh) > (int16_t)d->height) {
        return;
    }

    const uint8_t *rows = g_font8x16[(uint8_t)(c - ' ')];
    uint16_t block[24u * 48u];

    for (uint8_t r = 0u; r < 16u; ++r) {
        uint8_t mask = rows[r];
        for (uint8_t sy = 0u; sy < scale; ++sy) {
            uint16_t *line = &block[(r * scale + sy) * gw];
            for (uint8_t col = 0u; col < 8u; ++col) {
                uint16_t px = ((mask & (0x80u >> col)) != 0u) ? fg : bg;
                for (uint8_t sx = 0u; sx < scale; ++sx) {
                    *line++ = px;
                }
            }
        }
    }
    d->draw_bitmap((uint16_t)x, (uint16_t)y, gw, gh, block);
}

void gfx_text(const gfx_display_t *d, int16_t x, int16_t y, const char *s, uint16_t fg, uint16_t bg, uint8_t scale)
{
    if (d == 0 || s == 0) {
        return;
    }
    int16_t cx  = x;
    int16_t adv = (int16_t)(8 * scale);

    while (*s != '\0') {
        if (*s == '\n') {
            cx = x;
            y  = (int16_t)(y + 16 * scale + 2);
        } else {
            gfx_char(d, cx, y, *s, fg, bg, scale);
            cx = (int16_t)(cx + adv);
        }
        s++;
    }
}

void gfx_int(const gfx_display_t *d, int16_t x, int16_t y, int32_t val, uint16_t fg, uint16_t bg, uint8_t scale)
{
    char str[16];
    char rev[12];
    uint8_t si = 0u;
    uint8_t ri = 0u;
    uint32_t u;

    if (val < 0) {
        str[si++] = '-';
        u = (uint32_t)(-(val + 1)) + 1u;
    } else {
        u = (uint32_t)val;
    }
    do {
        rev[ri++] = (char)('0' + (u % 10u));
        u /= 10u;
    } while (u > 0u);

    while (ri > 0u) {
        str[si++] = rev[--ri];
    }
    str[si] = '\0';

    gfx_text(d, x, y, str, fg, bg, scale);
}

void gfx_button_draw(const gfx_display_t *d, const gfx_button_t *b, bool active)
{
    if (d == 0 || b == 0) {
        return;
    }
    uint16_t bg = active ? COLOR_GREEN : b->fill;
    uint16_t fg = active ? COLOR_BLACK : b->text_col;

    gfx_fill_rect(d, b->x, b->y, b->w, b->h, bg);
    gfx_rect(d, b->x, b->y, b->w, b->h, active ? COLOR_WHITE : COLOR_CYAN);

    if (b->label != 0) {
        int16_t tw = (int16_t)(strlen(b->label) * 8);
        int16_t tx = (int16_t)(b->x + (b->w - tw) / 2);
        int16_t ty = (int16_t)(b->y + (b->h - 16) / 2);
        gfx_text(d, tx, ty, b->label, fg, bg, 1u);
    }
}

bool gfx_button_contains(const gfx_button_t *b, uint16_t px, uint16_t py)
{
    if (b == 0) {
        return false;
    }
    return ((int16_t)px >= b->x) && ((int16_t)px < (b->x + b->w)) &&
           ((int16_t)py >= b->y) && ((int16_t)py < (b->y + b->h));
}
