#include "panel_demo_ui.h"
#include "board.h"

static gfx_button_t s_btns[3];
static bool         s_led0_on  = false;
static bool         s_led1_on  = false;
static bool         s_prev_dn  = false;
static uint16_t     s_brush    = COLOR_CYAN;
static int16_t      s_canvas_y = 0;
static int16_t      s_canvas_h = 0;

static void draw_footer(const gfx_display_t *d, uint16_t x, uint16_t y, bool down)
{
    int16_t fy = (int16_t)(d->height - 22);
    gfx_fill_rect(d, 0, fy, (int16_t)d->width, 22, COLOR_CARD_BG);
    gfx_text(d, 8, (int16_t)(fy + 3), down ? "DOWN X:" : "UP   X:", COLOR_SLATE, COLOR_CARD_BG, 1u);
    gfx_int(d, 68, (int16_t)(fy + 3), x, COLOR_GREEN, COLOR_CARD_BG, 1u);
    gfx_text(d, 108, (int16_t)(fy + 3), "Y:", COLOR_SLATE, COLOR_CARD_BG, 1u);
    gfx_int(d, 128, (int16_t)(fy + 3), y, COLOR_GREEN, COLOR_CARD_BG, 1u);
}

void panel_demo_init(const gfx_display_t *d)
{
    gfx_clear(d, COLOR_NAVY_BG);

    gfx_fill_rect(d, 0, 0, (int16_t)d->width, 32, COLOR_HEADER_BG);
    gfx_text(d, 8, 8, d->title, COLOR_WHITE, COLOR_HEADER_BG, 1u);

    gfx_text(d, 8, 42, "Bare-Metal SDK (No LVGL)", COLOR_CYAN, COLOR_NAVY_BG, 1u);
    gfx_text(d, 8, 62, "Uptime (s):", COLOR_SLATE, COLOR_NAVY_BG, 1u);
    gfx_int(d, 104, 62, 0, COLOR_AMBER, COLOR_NAVY_BG, 1u);

    int16_t pad = 6;
    int16_t bw  = (int16_t)((d->width - 4 * pad) / 3);
    int16_t by  = 86;
    int16_t bh  = (d->height >= 480u) ? 44 : 34;

    s_btns[0] = (gfx_button_t){ pad, by, bw, bh, COLOR_CARD_BG, COLOR_WHITE, "LED 0" };
    s_btns[1] = (gfx_button_t){ (int16_t)(2 * pad + bw), by, bw, bh, COLOR_CARD_BG, COLOR_WHITE, "LED 1" };
    s_btns[2] = (gfx_button_t){ (int16_t)(3 * pad + 2 * bw), by, bw, bh, COLOR_CRIMSON, COLOR_WHITE, "CLEAR" };

    gfx_button_draw(d, &s_btns[0], s_led0_on);
    gfx_button_draw(d, &s_btns[1], s_led1_on);
    gfx_button_draw(d, &s_btns[2], false);

    s_canvas_y = (int16_t)(by + bh + 10);
    s_canvas_h = (int16_t)(d->height - s_canvas_y - 28);
    gfx_fill_rect(d, 6, s_canvas_y, (int16_t)(d->width - 12), s_canvas_h, COLOR_BLACK);
    gfx_rect(d, 6, s_canvas_y, (int16_t)(d->width - 12), s_canvas_h, COLOR_BORDER);
    gfx_text(d, 16, (int16_t)(s_canvas_y + 10), "Touch Buttons or Sketch Here", COLOR_SLATE, COLOR_BLACK, 1u);

    draw_footer(d, 0u, 0u, false);
}

void panel_demo_on_touch(const gfx_display_t *d, const gfx_touch_t *tp)
{
    if (tp == 0) {
        return;
    }
    if (tp->pressed) {
        if (!s_prev_dn) {
            if (gfx_button_contains(&s_btns[0], tp->x, tp->y)) {
                s_led0_on = !s_led0_on;
                board_led_set(0u, s_led0_on);
                gfx_button_draw(d, &s_btns[0], s_led0_on);
                s_brush = s_led0_on ? COLOR_GREEN : COLOR_CYAN;
            } else if (gfx_button_contains(&s_btns[1], tp->x, tp->y)) {
                s_led1_on = !s_led1_on;
                board_led_set(1u, s_led1_on);
                gfx_button_draw(d, &s_btns[1], s_led1_on);
                s_brush = s_led1_on ? COLOR_AMBER : COLOR_CYAN;
            } else if (gfx_button_contains(&s_btns[2], tp->x, tp->y)) {
                gfx_fill_rect(d, 7, (int16_t)(s_canvas_y + 1),
                              (int16_t)(d->width - 14), (int16_t)(s_canvas_h - 2), COLOR_BLACK);
            }
        }

        if ((int16_t)tp->x > 10 && (int16_t)tp->x < ((int16_t)d->width - 10) &&
            (int16_t)tp->y > (s_canvas_y + 4) && (int16_t)tp->y < (s_canvas_y + s_canvas_h - 4)) {
            gfx_fill_circle(d, (int16_t)tp->x, (int16_t)tp->y, 3, s_brush);
        }
        draw_footer(d, tp->x, tp->y, true);
    } else if (s_prev_dn) {
        draw_footer(d, tp->x, tp->y, false);
    }
    s_prev_dn = tp->pressed;
}

void panel_demo_on_second(const gfx_display_t *d, uint32_t seconds)
{
    gfx_fill_rect(d, 104, 62, 80, 16, COLOR_NAVY_BG);
    gfx_int(d, 104, 62, (int32_t)seconds, COLOR_AMBER, COLOR_NAVY_BG, 1u);
}
