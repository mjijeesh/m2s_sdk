#include "dashboard_ui.h"
#include "lvgl_port.h"
#include "board.h"

typedef struct {
    lv_obj_t   *page_gauge;
    lv_obj_t   *page_ctrl;
    lv_obj_t   *arc;
    lv_obj_t   *arc_lbl;
    lv_obj_t   *load_bar;
    lv_obj_t   *uptime_lbl;
    lv_obj_t   *sweep_btn_lbl;
    lv_obj_t   *sw_led0;
    lv_obj_t   *sw_led1;
    lv_obj_t   *slider;
    lv_obj_t   *slider_lbl;
    lv_group_t *grp_gauge;
    lv_group_t *grp_ctrl;
    bool        on_ctrl_page;
    bool        auto_sweep;
    int32_t     level;
    int32_t     sweep_step;
    uint32_t    ticks_200ms;
} dash_ui_t;

static dash_ui_t s_ui;

static void sync_level_widgets(int32_t val)
{
    char buf[24];
    if (val < 0)   { val = 0; }
    if (val > 100) { val = 100; }
    s_ui.level = val;

    if (s_ui.arc != NULL && lv_arc_get_value(s_ui.arc) != val) {
        lv_arc_set_value(s_ui.arc, val);
    }
    if (s_ui.load_bar != NULL) {
        lv_bar_set_value(s_ui.load_bar, val, LV_ANIM_OFF);
    }
    if (s_ui.slider != NULL && lv_slider_get_value(s_ui.slider) != val) {
        lv_slider_set_value(s_ui.slider, val, LV_ANIM_OFF);
    }
    if (s_ui.arc_lbl != NULL) {
        lv_snprintf(buf, sizeof(buf), "%d%%", (int)val);
        lv_label_set_text(s_ui.arc_lbl, buf);
    }
    if (s_ui.slider_lbl != NULL) {
        lv_snprintf(buf, sizeof(buf), "Set Level: %d%%", (int)val);
        lv_label_set_text(s_ui.slider_lbl, buf);
    }
}

static void on_arc_changed(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED) {
        s_ui.auto_sweep = false;
        lv_label_set_text(s_ui.sweep_btn_lbl, "Sweep: MANUAL");
        sync_level_widgets(lv_arc_get_value(s_ui.arc));
    }
}

static void on_slider_changed(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED) {
        s_ui.auto_sweep = false;
        lv_label_set_text(s_ui.sweep_btn_lbl, "Sweep: MANUAL");
        sync_level_widgets(lv_slider_get_value(s_ui.slider));
    }
}

static void on_sweep_toggle(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        s_ui.auto_sweep = !s_ui.auto_sweep;
        lv_label_set_text(s_ui.sweep_btn_lbl, s_ui.auto_sweep ? "Sweep: AUTO" : "Sweep: MANUAL");
    }
}

static void on_page_btn(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        dashboard_ui_toggle_page();
    }
}

static void on_led0_sw(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED) {
        bool on = lv_obj_has_state(s_ui.sw_led0, LV_STATE_CHECKED);
        board_led_set(0u, on);
    }
}

static void on_led1_sw(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED) {
        bool on = lv_obj_has_state(s_ui.sw_led1, LV_STATE_CHECKED);
        board_led_set(1u, on);
    }
}

static void dash_timer_cb(lv_timer_t *t)
{
    (void)t;
    s_ui.ticks_200ms++;

    if (s_ui.auto_sweep) {
        int32_t next = s_ui.level + s_ui.sweep_step;
        if (next >= 95) { next = 95; s_ui.sweep_step = -5; }
        if (next <= 10) { next = 10; s_ui.sweep_step =  5; }
        sync_level_widgets(next);
    }

    if ((s_ui.ticks_200ms % 5u) == 0u && s_ui.uptime_lbl != NULL) {
        char buf[32];
        uint32_t sec = s_ui.ticks_200ms / 5u;
        lv_snprintf(buf, sizeof(buf), "Up: %02u:%02u", (unsigned)(sec / 60u), (unsigned)(sec % 60u));
        lv_label_set_text(s_ui.uptime_lbl, buf);
    }
}

static void set_obj_hidden(lv_obj_t *obj, bool hidden)
{
    if (hidden) {
        //lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_hidden(obj, true);
    } else {
       // lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_hidden(obj, false);
    }
}

void dashboard_ui_toggle_page(void)
{
    s_ui.on_ctrl_page = !s_ui.on_ctrl_page;
    set_obj_hidden(s_ui.page_gauge, s_ui.on_ctrl_page);
    set_obj_hidden(s_ui.page_ctrl, !s_ui.on_ctrl_page);
    lvgl_port_bind_focus_group(s_ui.on_ctrl_page ? s_ui.grp_ctrl : s_ui.grp_gauge);
}

void dashboard_ui_create(int32_t hor_res, int32_t ver_res)
{
    bool tall = (ver_res >= 400);

    s_ui = (dash_ui_t){
        .auto_sweep = true,
        .level      = 55,
        .sweep_step = 5
    };

    lv_obj_t *scr = lv_screen_active();
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x0F172Au), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_scrollable(scr, false);

    /* Top Title Banner */
    lv_obj_t *hdr = lv_obj_create(scr);
    lv_obj_set_size(hdr, hor_res, 36);
    lv_obj_align(hdr, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(hdr, lv_color_hex(0x1E293Bu), 0);
    lv_obj_set_style_border_width(hdr, 0, 0);
    lv_obj_set_style_radius(hdr, 0, 0);
    lv_obj_set_style_pad_hor(hdr, 10, 0);
    lv_obj_set_scrollable(hdr, false);

    lv_obj_t *title = lv_label_create(hdr);
    lv_label_set_text(title, "SF2 LVGL v9");
    lv_obj_set_style_text_color(title, lv_color_hex(0x38BDF8u), 0);
    lv_obj_align(title, LV_ALIGN_LEFT_MID, 0, 0);

    s_ui.uptime_lbl = lv_label_create(hdr);
    lv_label_set_text(s_ui.uptime_lbl, "Up: 00:00");
    lv_obj_set_style_text_color(s_ui.uptime_lbl, lv_color_hex(0x94A3B8u), 0);
    lv_obj_align(s_ui.uptime_lbl, LV_ALIGN_RIGHT_MID, 0, 0);

    /* --- Page 1: Gauge Overview --- */
    s_ui.page_gauge = lv_obj_create(scr);
    lv_obj_set_size(s_ui.page_gauge, hor_res, ver_res - 36);
    lv_obj_align(s_ui.page_gauge, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(s_ui.page_gauge, lv_color_hex(0x0F172Au), 0);
    lv_obj_set_style_bg_opa(s_ui.page_gauge, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_ui.page_gauge, 0, 0);
    lv_obj_set_style_radius(s_ui.page_gauge, 0, 0);
    lv_obj_set_scrollable(s_ui.page_gauge, false);

    int32_t arc_sz = tall ? 190 : 126;
    s_ui.arc = lv_arc_create(s_ui.page_gauge);
    lv_obj_set_size(s_ui.arc, arc_sz, arc_sz);
    lv_obj_align(s_ui.arc, LV_ALIGN_TOP_MID, 0, tall ? 18 : 6);
    lv_arc_set_rotation(s_ui.arc, 135);
    lv_arc_set_bg_angles(s_ui.arc, 0, 270);
    lv_arc_set_range(s_ui.arc, 0, 100);
    lv_obj_add_event_cb(s_ui.arc, on_arc_changed, LV_EVENT_VALUE_CHANGED, NULL);

    s_ui.arc_lbl = lv_label_create(s_ui.arc);
    lv_obj_set_style_text_font(s_ui.arc_lbl, &lv_font_montserrat_20, 0);
    lv_obj_center(s_ui.arc_lbl);

    s_ui.load_bar = lv_bar_create(s_ui.page_gauge);
    lv_obj_set_size(s_ui.load_bar, hor_res - 36, tall ? 18 : 14);
    lv_obj_align(s_ui.load_bar, LV_ALIGN_TOP_MID, 0, tall ? 232 : 144);
    lv_bar_set_range(s_ui.load_bar, 0, 100);

    lv_obj_t *btn_sweep = lv_button_create(s_ui.page_gauge);
    lv_obj_set_size(btn_sweep, (hor_res - 36) / 2, tall ? 44 : 34);
    lv_obj_align(btn_sweep, LV_ALIGN_BOTTOM_LEFT, 12, -12);
    lv_obj_add_event_cb(btn_sweep, on_sweep_toggle, LV_EVENT_CLICKED, NULL);
    s_ui.sweep_btn_lbl = lv_label_create(btn_sweep);
    lv_label_set_text(s_ui.sweep_btn_lbl, "Sweep: AUTO");
    lv_obj_center(s_ui.sweep_btn_lbl);

    lv_obj_t *btn_to_ctrl = lv_button_create(s_ui.page_gauge);
    lv_obj_set_size(btn_to_ctrl, (hor_res - 36) / 2, tall ? 44 : 34);
    lv_obj_align(btn_to_ctrl, LV_ALIGN_BOTTOM_RIGHT, -12, -12);
    lv_obj_add_event_cb(btn_to_ctrl, on_page_btn, LV_EVENT_CLICKED, NULL);
    lv_obj_t *lbl_to_ctrl = lv_label_create(btn_to_ctrl);
    lv_label_set_text(lbl_to_ctrl, "Controls ->");
    lv_obj_center(lbl_to_ctrl);

    /* --- Page 2: Board LED & Slider Controls --- */
    s_ui.page_ctrl = lv_obj_create(scr);
    lv_obj_set_size(s_ui.page_ctrl, hor_res, ver_res - 36);
    lv_obj_align(s_ui.page_ctrl, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(s_ui.page_ctrl, lv_color_hex(0x0F172Au), 0);
    lv_obj_set_style_bg_opa(s_ui.page_ctrl, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_ui.page_ctrl, 0, 0);
    lv_obj_set_style_radius(s_ui.page_ctrl, 0, 0);
    lv_obj_set_scrollable(s_ui.page_ctrl, false);

    lv_obj_t *l0 = lv_label_create(s_ui.page_ctrl);
    lv_label_set_text(l0, "Creative Board LED 0");
    lv_obj_align(l0, LV_ALIGN_TOP_LEFT, 16, tall ? 26 : 16);
    s_ui.sw_led0 = lv_switch_create(s_ui.page_ctrl);
    lv_obj_align(s_ui.sw_led0, LV_ALIGN_TOP_RIGHT, -16, tall ? 20 : 10);
    lv_obj_add_event_cb(s_ui.sw_led0, on_led0_sw, LV_EVENT_VALUE_CHANGED, NULL);

    lv_obj_t *l1 = lv_label_create(s_ui.page_ctrl);
    lv_label_set_text(l1, "Creative Board LED 1");
    lv_obj_align(l1, LV_ALIGN_TOP_LEFT, 16, tall ? 86 : 60);
    s_ui.sw_led1 = lv_switch_create(s_ui.page_ctrl);
    lv_obj_align(s_ui.sw_led1, LV_ALIGN_TOP_RIGHT, -16, tall ? 80 : 54);
    lv_obj_add_event_cb(s_ui.sw_led1, on_led1_sw, LV_EVENT_VALUE_CHANGED, NULL);

    s_ui.slider_lbl = lv_label_create(s_ui.page_ctrl);
    lv_obj_align(s_ui.slider_lbl, LV_ALIGN_TOP_LEFT, 16, tall ? 152 : 106);

    s_ui.slider = lv_slider_create(s_ui.page_ctrl);
    lv_obj_set_width(s_ui.slider, hor_res - 36);
    lv_obj_align(s_ui.slider, LV_ALIGN_TOP_MID, 0, tall ? 186 : 134);
    lv_slider_set_range(s_ui.slider, 0, 100);
    lv_obj_add_event_cb(s_ui.slider, on_slider_changed, LV_EVENT_VALUE_CHANGED, NULL);

    lv_obj_t *btn_back = lv_button_create(s_ui.page_ctrl);
    lv_obj_set_size(btn_back, hor_res - 32, tall ? 44 : 34);
    lv_obj_align(btn_back, LV_ALIGN_BOTTOM_MID, 0, -12);
    lv_obj_add_event_cb(btn_back, on_page_btn, LV_EVENT_CLICKED, NULL);
    lv_obj_t *lbl_back = lv_label_create(btn_back);
    lv_label_set_text(lbl_back, "<- Back to Gauge");
    lv_obj_center(lbl_back);

    /* Focus Groups for SW2/SW3 Navigation */
    s_ui.grp_gauge = lv_group_create();
    lv_group_add_obj(s_ui.grp_gauge, btn_sweep);
    lv_group_add_obj(s_ui.grp_gauge, btn_to_ctrl);

    s_ui.grp_ctrl = lv_group_create();
    lv_group_add_obj(s_ui.grp_ctrl, s_ui.sw_led0);
    lv_group_add_obj(s_ui.grp_ctrl, s_ui.sw_led1);
    lv_group_add_obj(s_ui.grp_ctrl, btn_back);

    set_obj_hidden(s_ui.page_ctrl, true);
    lvgl_port_bind_focus_group(s_ui.grp_gauge);

    sync_level_widgets(55);
    lv_timer_create(dash_timer_cb, 200u, NULL);
}
