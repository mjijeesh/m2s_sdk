#include "keypad_ui.h"
#include "board.h"
#include <string.h>

#define PAGE_CONTROLS       0u
#define PAGE_TELEMETRY      1u
#define P0_ITEM_COUNT       5u
#define P1_ITEM_COUNT       3u

static const char *const k_modes[3] = { "MANUAL", "SWEEP ", "PULSE " };

typedef struct {
    uint8_t  page;
    uint8_t  focus_idx;
    bool     led0_on;
    bool     led1_on;
    uint8_t  mode_idx;
    int32_t  level_pct;
    uint32_t action_count;
    uint32_t last_sim_ms;
    uint32_t last_sec_ms;
    uint32_t uptime_s;
    int8_t   sweep_dir;
} kp_state_t;

static kp_state_t s_st;

static uint8_t item_count_for_page(uint8_t page)
{
    return (page == PAGE_CONTROLS) ? P0_ITEM_COUNT : P1_ITEM_COUNT;
}

static void draw_focus_frame(const gfx_display_t *d, int16_t x, int16_t y, int16_t w, int16_t h, bool focused)
{
    uint16_t c_outer = focused ? COLOR_CYAN  : COLOR_BORDER;
    uint16_t c_inner = focused ? COLOR_WHITE : COLOR_NAVY_BG;
    gfx_rect(d, x, y, w, h, c_outer);
    gfx_rect(d, (int16_t)(x - 1), (int16_t)(y - 1), (int16_t)(w + 2), (int16_t)(h + 2),
             focused ? COLOR_CYAN : COLOR_NAVY_BG);
    gfx_rect(d, (int16_t)(x + 1), (int16_t)(y + 1), (int16_t)(w - 2), (int16_t)(h - 2), c_inner);
}

static void draw_header(const gfx_display_t *d)
{
    gfx_fill_rect(d, 0, 0, (int16_t)d->width, 32, COLOR_HEADER_BG);
    gfx_text(d, 8, 8, (s_st.page == PAGE_CONTROLS) ? "P1: SW2/SW3 CONTROLS" : "P2: LIVE TELEMETRY",
             COLOR_WHITE, COLOR_HEADER_BG, 1u);
}

static void draw_footer_event(const gfx_display_t *d, const char *badge, uint16_t col)
{
    int16_t fy = (int16_t)(d->height - 24);
    gfx_fill_rect(d, 0, fy, (int16_t)d->width, 24, COLOR_CARD_BG);
    gfx_text(d, 8, (int16_t)(fy + 4), badge, col, COLOR_CARD_BG, 1u);
}

static void draw_level_bar(const gfx_display_t *d, int16_t y)
{
    int16_t bx = 14;
    int16_t bw = (int16_t)(d->width - 28);
    int16_t bh = (d->height >= 480u) ? 28 : 20;
    int16_t fill_w = (int16_t)(((bw - 4) * s_st.level_pct) / 100);

    gfx_rect(d, bx, y, bw, bh, COLOR_BORDER);
    if (fill_w > 0) {
        uint16_t bar_col = (s_st.level_pct >= 80) ? COLOR_CRIMSON : COLOR_GREEN;
        gfx_fill_rect(d, (int16_t)(bx + 2), (int16_t)(y + 2), fill_w, (int16_t)(bh - 4), bar_col);
    }
    if (fill_w < (bw - 4)) {
        gfx_fill_rect(d, (int16_t)(bx + 2 + fill_w), (int16_t)(y + 2),
                      (int16_t)((bw - 4) - fill_w), (int16_t)(bh - 4), COLOR_BLACK);
    }
}

static void draw_controls_item(const gfx_display_t *d, uint8_t idx)
{
    bool tall = (d->height >= 480u);
    int16_t rx   = 12;
    int16_t rw   = (int16_t)(d->width - 24);
    int16_t rh   = tall ? 48 : 34;
    int16_t step = tall ? 62 : 43;
    int16_t y0   = tall ? 52 : 40;
    int16_t ry   = (int16_t)(y0 + idx * step);
    bool    foc  = (s_st.focus_idx == idx);

    uint16_t bg = (idx == 4u) ? COLOR_HEADER_BG : COLOR_CARD_BG;
    gfx_fill_rect(d, rx, ry, rw, rh, bg);
    int16_t ty = (int16_t)(ry + (rh - 16) / 2);

    switch (idx) {
        case 0u:
            gfx_text(d, (int16_t)(rx + 10), ty, "Board LED 0", COLOR_WHITE, bg, 1u);
            gfx_text(d, (int16_t)(rx + rw - 44), ty, s_st.led0_on ? "[ON]" : " OFF",
                     s_st.led0_on ? COLOR_GREEN : COLOR_SLATE, bg, 1u);
            break;
        case 1u:
            gfx_text(d, (int16_t)(rx + 10), ty, "Board LED 1", COLOR_WHITE, bg, 1u);
            gfx_text(d, (int16_t)(rx + rw - 44), ty, s_st.led1_on ? "[ON]" : " OFF",
                     s_st.led1_on ? COLOR_AMBER : COLOR_SLATE, bg, 1u);
            break;
        case 2u:
            gfx_text(d, (int16_t)(rx + 10), ty, "Mode:", COLOR_WHITE, bg, 1u);
            gfx_text(d, (int16_t)(rx + rw - 64), ty, k_modes[s_st.mode_idx], COLOR_CYAN, bg, 1u);
            break;
        case 3u:
            gfx_text(d, (int16_t)(rx + 10), ty, "Level (+10%):", COLOR_WHITE, bg, 1u);
            gfx_int(d, (int16_t)(rx + rw - 48), ty, s_st.level_pct, COLOR_AMBER, bg, 1u);
            gfx_text(d, (int16_t)(rx + rw - 20), ty, "%", COLOR_SLATE, bg, 1u);
            break;
        case 4u:
            gfx_text(d, (int16_t)(rx + (rw - 160) / 2), ty, "Open Telemetry ->", COLOR_WHITE, bg, 1u);
            break;
        default:
            break;
    }

    draw_focus_frame(d, rx, ry, rw, rh, foc);
}

static void draw_telemetry_values(const gfx_display_t *d)
{
    bool tall = (d->height >= 480u);
    int16_t val_y = tall ? 110 : 74;
    int16_t bar_y = tall ? 190 : 128;

    gfx_fill_rect(d, (int16_t)(d->width / 2 - 64), val_y, 136, 52, COLOR_NAVY_BG);
    gfx_int(d, (int16_t)(d->width / 2 - 44), val_y, s_st.level_pct, COLOR_WHITE, COLOR_NAVY_BG, tall ? 3u : 2u);
    gfx_text(d, (int16_t)(d->width / 2 + 32), (int16_t)(val_y + (tall ? 16 : 8)), "%", COLOR_CYAN, COLOR_NAVY_BG, 2u);

    draw_level_bar(d, bar_y);
}

static void draw_telemetry_buttons(const gfx_display_t *d)
{
    bool tall = (d->height >= 480u);
    int16_t gap = 8;
    int16_t bw  = (int16_t)((d->width - 4 * gap) / 3);
    int16_t bh  = tall ? 46 : 34;
    int16_t by  = (int16_t)(d->height - bh - 40);
    static const char *const k_lbls[3] = { "-10%", "+10%", "<-Back" };

    for (uint8_t i = 0u; i < P1_ITEM_COUNT; ++i) {
        int16_t bx  = (int16_t)(gap + i * (bw + gap));
        uint16_t bg = (i == 2u) ? COLOR_HEADER_BG : COLOR_CARD_BG;
        gfx_fill_rect(d, bx, by, bw, bh, bg);
        int16_t tw = (int16_t)(strlen(k_lbls[i]) * 8);
        gfx_text(d, (int16_t)(bx + (bw - tw) / 2), (int16_t)(by + (bh - 16) / 2),
                 k_lbls[i], COLOR_WHITE, bg, 1u);
        draw_focus_frame(d, bx, by, bw, bh, (s_st.focus_idx == i));
    }
}

static void render_full_page(const gfx_display_t *d)
{
    gfx_clear(d, COLOR_NAVY_BG);
    draw_header(d);

    if (s_st.page == PAGE_CONTROLS) {
        for (uint8_t i = 0u; i < P0_ITEM_COUNT; ++i) {
            draw_controls_item(d, i);
        }
        if (d->height >= 480u) {
            gfx_text(d, 12, 376, "SW2: Tap=Next  | Hold=Prev", COLOR_SLATE, COLOR_NAVY_BG, 1u);
            gfx_text(d, 12, 396, "SW3: Tap=Enter | Hold=Page", COLOR_SLATE, COLOR_NAVY_BG, 1u);
        }
    } else {
        bool tall = (d->height >= 480u);
        gfx_text(d, 14, 44, "Mode:", COLOR_SLATE, COLOR_NAVY_BG, 1u);
        gfx_text(d, 60, 44, k_modes[s_st.mode_idx], COLOR_CYAN, COLOR_NAVY_BG, 1u);

        gfx_text(d, (int16_t)(d->width - 120), 44, "Up:", COLOR_SLATE, COLOR_NAVY_BG, 1u);
        gfx_int(d, (int16_t)(d->width - 88), 44, (int32_t)s_st.uptime_s, COLOR_AMBER, COLOR_NAVY_BG, 1u);

        if (tall) {
            gfx_text(d, 14, 244, "Actions:", COLOR_SLATE, COLOR_NAVY_BG, 1u);
            gfx_int(d, 86, 244, (int32_t)s_st.action_count, COLOR_GREEN, COLOR_NAVY_BG, 1u);
        }

        draw_telemetry_values(d);
        draw_telemetry_buttons(d);
    }

    draw_footer_event(d, "SW2:Next/Prev  SW3:Sel/Page", COLOR_SLATE);
}

void keypad_ui_init(const gfx_display_t *disp)
{
    s_st = (kp_state_t){
        .page      = PAGE_CONTROLS,
        .focus_idx = 0u,
        .level_pct = 60,
        .sweep_dir = 1
    };
    render_full_page(disp);
}

static void activate_focused_item(const gfx_display_t *d)
{
    s_st.action_count++;

    if (s_st.page == PAGE_CONTROLS) {
        switch (s_st.focus_idx) {
            case 0u:
                s_st.led0_on = !s_st.led0_on;
                board_led_set(0u, s_st.led0_on);
                draw_controls_item(d, 0u);
                break;
            case 1u:
                s_st.led1_on = !s_st.led1_on;
                board_led_set(1u, s_st.led1_on);
                draw_controls_item(d, 1u);
                break;
            case 2u:
                s_st.mode_idx = (uint8_t)((s_st.mode_idx + 1u) % 3u);
                draw_controls_item(d, 2u);
                break;
            case 3u:
                s_st.mode_idx  = 0u;
                s_st.level_pct = (s_st.level_pct <= 90) ? (s_st.level_pct + 10) : 0;
                draw_controls_item(d, 2u);
                draw_controls_item(d, 3u);
                break;
            case 4u:
                s_st.page      = PAGE_TELEMETRY;
                s_st.focus_idx = 0u;
                render_full_page(d);
                return;
            default:
                break;
        }
    } else {
        switch (s_st.focus_idx) {
            case 0u:
                s_st.mode_idx  = 0u;
                s_st.level_pct = (s_st.level_pct >= 10) ? (s_st.level_pct - 10) : 100;
                draw_telemetry_values(d);
                break;
            case 1u:
                s_st.mode_idx  = 0u;
                s_st.level_pct = (s_st.level_pct <= 90) ? (s_st.level_pct + 10) : 0;
                draw_telemetry_values(d);
                break;
            case 2u:
                s_st.page      = PAGE_CONTROLS;
                s_st.focus_idx = 0u;
                render_full_page(d);
                return;
            default:
                break;
        }
        if (d->height >= 480u) {
            gfx_fill_rect(d, 86, 244, 64, 16, COLOR_NAVY_BG);
            gfx_int(d, 86, 244, (int32_t)s_st.action_count, COLOR_GREEN, COLOR_NAVY_BG, 1u);
        }
    }
}

void keypad_ui_on_key(const gfx_display_t *d, key_nav_event_t evt)
{
    uint8_t count = item_count_for_page(s_st.page);
    uint8_t prev  = s_st.focus_idx;

    switch (evt) {
        case KEY_EVT_NEXT:
            s_st.focus_idx = (uint8_t)((s_st.focus_idx + 1u) % count);
            if (s_st.page == PAGE_CONTROLS) {
                draw_controls_item(d, prev);
                draw_controls_item(d, s_st.focus_idx);
            } else {
                draw_telemetry_buttons(d);
            }
            draw_footer_event(d, "[SW2 TAP]  Focus Next", COLOR_CYAN);
            board_console_write("[KEY] SW2 Short -> Focus Next\r\n");
            break;

        case KEY_EVT_PREV:
            s_st.focus_idx = (uint8_t)((s_st.focus_idx + count - 1u) % count);
            if (s_st.page == PAGE_CONTROLS) {
                draw_controls_item(d, prev);
                draw_controls_item(d, s_st.focus_idx);
            } else {
                draw_telemetry_buttons(d);
            }
            draw_footer_event(d, "[SW2 HOLD] Focus Previous", COLOR_AMBER);
            board_console_write("[KEY] SW2 Long  -> Focus Previous\r\n");
            break;

        case KEY_EVT_SELECT:
            activate_focused_item(d);
            draw_footer_event(d, "[SW3 TAP]  Select / Toggle", COLOR_GREEN);
            board_console_write("[KEY] SW3 Short -> Select / Toggle\r\n");
            break;

        case KEY_EVT_PAGE:
            s_st.page      = (s_st.page == PAGE_CONTROLS) ? PAGE_TELEMETRY : PAGE_CONTROLS;
            s_st.focus_idx = 0u;
            render_full_page(d);
            draw_footer_event(d, "[SW3 HOLD] Switched Page", COLOR_CRIMSON);
            board_console_write("[KEY] SW3 Long  -> Switched Page\r\n");
            break;

        default:
            break;
    }
}

void keypad_ui_on_tick(const gfx_display_t *d, uint32_t ms_now)
{
    if ((ms_now - s_st.last_sim_ms) >= 200u) {
        s_st.last_sim_ms = ms_now;

        if (s_st.mode_idx == 1u) {
            s_st.level_pct += s_st.sweep_dir * 5;
            if (s_st.level_pct >= 100) { s_st.level_pct = 100; s_st.sweep_dir = -1; }
            if (s_st.level_pct <= 0)   { s_st.level_pct = 0;   s_st.sweep_dir =  1; }
        } else if (s_st.mode_idx == 2u) {
            s_st.level_pct = (s_st.level_pct > 50) ? 20 : 85;
        }

        if (s_st.mode_idx != 0u) {
            if (s_st.page == PAGE_CONTROLS) {
                draw_controls_item(d, 3u);
            } else {
                draw_telemetry_values(d);
            }
        }
    }

    if ((ms_now - s_st.last_sec_ms) >= 1000u) {
        s_st.last_sec_ms += 1000u;
        s_st.uptime_s++;
        if (s_st.page == PAGE_TELEMETRY) {
            gfx_fill_rect(d, (int16_t)(d->width - 88), 44, 68, 16, COLOR_NAVY_BG);
            gfx_int(d, (int16_t)(d->width - 88), 44, (int32_t)s_st.uptime_s, COLOR_AMBER, COLOR_NAVY_BG, 1u);
        }
    }
}
