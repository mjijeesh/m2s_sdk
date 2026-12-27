#include "speedometer_ui.h"

#define COL_BG_DARK             0x15171Au
#define COL_ARC_TRACK           0x3A2228u
#define COL_ARC_ACTIVE          0xEA3756u
#define COL_TEXT_WHITE          0xF4F6F8u
#define COL_ODO_VALUE           0xB8C0C8u
#define COL_TEXT_MUTED          0x68707Au
#define COL_GEAR_INACTIVE       0x68707Au
#define COL_GEAR_IDLE_DIM       0x4E555Eu
#define COL_BADGE_BORDER        0x4A2E35u
#define COL_BADGE_BG            0x191B1Fu
#define COL_HINT_TEXT           0x3E444Cu

static const char *const k_gear_names[SPEEDO_GEAR_COUNT] = { "P", "R", "N", "D" };
static const int16_t k_gear_x_tall[SPEEDO_GEAR_COUNT]    = { -84, -62, -40, 0 };
static const int16_t k_gear_x_compact[SPEEDO_GEAR_COUNT] = { -66, -48, -30, 0 };

typedef struct {
    bool                  is_tall;
    int16_t               dial_offset_y;
    int16_t               odo_offset_y;
    int16_t               gear_row_offset_y;
    lv_obj_t             *track_arc;
    lv_obj_t             *speed_arc;
    lv_obj_t             *odo_val_lbl;
    lv_obj_t             *odo_unit_lbl;
    lv_obj_t             *speed_lbl;
    lv_obj_t             *unit_lbl;
    lv_obj_t             *gear_badge;
    lv_obj_t             *gear_btns[SPEEDO_GEAR_COUNT];
    lv_obj_t             *gear_lbls[SPEEDO_GEAR_COUNT];
    lv_obj_t             *hint_lbl;
    speedo_ui_callbacks_t cbs;
} speedo_view_t;

static speedo_view_t s_view;

static int16_t get_gear_x_offset(speedo_gear_t gear)
{
    uint8_t idx = (gear < SPEEDO_GEAR_COUNT) ? (uint8_t)gear : (uint8_t)SPEEDO_GEAR_D;
    return s_view.is_tall ? k_gear_x_tall[idx] : k_gear_x_compact[idx];
}

static lv_obj_t *create_touch_hitbox(lv_obj_t *parent, int32_t w, int32_t h)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_set_size(box, w, h);
    lv_obj_set_style_bg_opa(box, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(box, 0, 0);
    lv_obj_set_style_pad_all(box, 0, 0);
    lv_obj_set_scrollable(box, false);
    lv_obj_set_clickable(box, true);
    return box;
}

static void on_arc_widget_event(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_PRESSING || code == LV_EVENT_VALUE_CHANGED) {
        int32_t val = lv_arc_get_value(s_view.speed_arc);
        speedometer_ui_set_speed(val);
        if (s_view.cbs.on_speed_dragged != NULL) {
            s_view.cbs.on_speed_dragged(val, s_view.cbs.user_ctx);
        }
    }
}

static void on_gear_widget_clicked(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        speedo_gear_t gear = (speedo_gear_t)(uintptr_t)lv_event_get_user_data(e);
        if (s_view.cbs.on_gear_selected != NULL) {
            s_view.cbs.on_gear_selected(gear, s_view.cbs.user_ctx);
        }
    }
}

static void on_center_speed_clicked(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED && s_view.cbs.on_center_tapped != NULL) {
        s_view.cbs.on_center_tapped(s_view.cbs.user_ctx);
    }
}

void speedometer_ui_create(lv_obj_t *parent,
                           int32_t hor_res,
                           int32_t ver_res,
                           const speedo_ui_callbacks_t *cbs)
{
    (void)hor_res;

    s_view.is_tall           = (ver_res >= 400);
    s_view.dial_offset_y     = s_view.is_tall ? -6 : -4;
    s_view.odo_offset_y      = s_view.is_tall ? -68 : -50;
    s_view.gear_row_offset_y = s_view.is_tall ? 104 : 78;
    s_view.cbs               = (cbs != NULL) ? *cbs : (speedo_ui_callbacks_t){ 0 };

    const int32_t dial_size        = s_view.is_tall ? 292 : 220;
    const int32_t arc_active_width = s_view.is_tall ? 9 : 7;
    const int32_t arc_track_width  = 2;
    const int32_t arc_track_pad    = (arc_active_width - arc_track_width) / 2;
    const int32_t speed_offset_y   = s_view.is_tall ? -10 : -8;
    const int32_t unit_offset_y    = s_view.is_tall ? 38 : 28;
    const int32_t gear_badge_size  = s_view.is_tall ? 46 : 36;

    lv_obj_set_style_bg_color(parent, lv_color_hex(COL_BG_DARK), 0);
    lv_obj_set_style_bg_opa(parent, LV_OPA_COVER, 0);
    lv_obj_set_scrollable(parent, false);

    s_view.track_arc = lv_arc_create(parent);
    lv_obj_set_size(s_view.track_arc, dial_size - (arc_track_pad * 2), dial_size - (arc_track_pad * 2));
    lv_obj_align(s_view.track_arc, LV_ALIGN_CENTER, 0, s_view.dial_offset_y);
    lv_arc_set_rotation(s_view.track_arc, 135);
    lv_arc_set_bg_angles(s_view.track_arc, 0, 270);
    lv_arc_set_value(s_view.track_arc, 0);
    lv_obj_set_style_arc_width(s_view.track_arc, arc_track_width, LV_PART_MAIN);
    lv_obj_set_style_arc_color(s_view.track_arc, lv_color_hex(COL_ARC_TRACK), LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(s_view.track_arc, false, LV_PART_MAIN);
    lv_obj_set_style_arc_opa(s_view.track_arc, LV_OPA_TRANSP, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(s_view.track_arc, LV_OPA_TRANSP, LV_PART_KNOB);
    lv_obj_set_clickable(s_view.track_arc, false);

    s_view.speed_arc = lv_arc_create(parent);
    lv_obj_set_size(s_view.speed_arc, dial_size, dial_size);
    lv_obj_align(s_view.speed_arc, LV_ALIGN_CENTER, 0, s_view.dial_offset_y);
    lv_arc_set_rotation(s_view.speed_arc, 135);
    lv_arc_set_bg_angles(s_view.speed_arc, 0, 270);
    lv_arc_set_range(s_view.speed_arc, SPEEDO_MIN_KMH, SPEEDO_MAX_KMH);
    lv_arc_set_value(s_view.speed_arc, SPEEDO_DEFAULT_KMH);
    lv_obj_set_style_arc_width(s_view.speed_arc, arc_active_width, LV_PART_MAIN);
    lv_obj_set_style_arc_opa(s_view.speed_arc, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_arc_width(s_view.speed_arc, arc_active_width, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(s_view.speed_arc, lv_color_hex(COL_ARC_ACTIVE), LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(s_view.speed_arc, false, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(s_view.speed_arc, LV_OPA_TRANSP, LV_PART_KNOB);
    lv_obj_set_style_pad_all(s_view.speed_arc, 0, LV_PART_KNOB);
    lv_obj_set_ext_click_area(s_view.speed_arc, 18);
    lv_obj_add_event_cb(s_view.speed_arc, on_arc_widget_event, LV_EVENT_ALL, NULL);

    s_view.odo_val_lbl = lv_label_create(parent);
    lv_obj_set_style_text_color(s_view.odo_val_lbl, lv_color_hex(COL_ODO_VALUE), 0);
    lv_label_set_text(s_view.odo_val_lbl, "9138");
    lv_obj_align(s_view.odo_val_lbl, LV_ALIGN_CENTER, -14, s_view.dial_offset_y + s_view.odo_offset_y);

    s_view.odo_unit_lbl = lv_label_create(parent);
    lv_label_set_text(s_view.odo_unit_lbl, "km");
    lv_obj_set_style_text_color(s_view.odo_unit_lbl, lv_color_hex(COL_TEXT_MUTED), 0);
    lv_obj_align(s_view.odo_unit_lbl, LV_ALIGN_CENTER, 20, s_view.dial_offset_y + s_view.odo_offset_y);

    lv_obj_t *speed_hit = create_touch_hitbox(parent, s_view.is_tall ? 148 : 116, s_view.is_tall ? 74 : 58);
    lv_obj_align(speed_hit, LV_ALIGN_CENTER, 0, s_view.dial_offset_y + speed_offset_y);
    lv_obj_add_event_cb(speed_hit, on_center_speed_clicked, LV_EVENT_CLICKED, NULL);

    s_view.speed_lbl = lv_label_create(speed_hit);
    lv_obj_set_style_text_font(s_view.speed_lbl, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(s_view.speed_lbl, lv_color_hex(COL_TEXT_WHITE), 0);
    lv_obj_center(s_view.speed_lbl);

    s_view.unit_lbl = lv_label_create(parent);
    lv_label_set_text(s_view.unit_lbl, "km/h");
    lv_obj_set_style_text_color(s_view.unit_lbl, lv_color_hex(COL_TEXT_MUTED), 0);
    lv_obj_align(s_view.unit_lbl, LV_ALIGN_CENTER, 0, s_view.dial_offset_y + unit_offset_y);

    s_view.gear_badge = lv_obj_create(parent);
    lv_obj_set_size(s_view.gear_badge, gear_badge_size, gear_badge_size);
    lv_obj_set_style_radius(s_view.gear_badge, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(s_view.gear_badge, lv_color_hex(COL_BADGE_BG), 0);
    lv_obj_set_style_bg_opa(s_view.gear_badge, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_view.gear_badge, 2, 0);
    lv_obj_set_style_border_color(s_view.gear_badge, lv_color_hex(COL_BADGE_BORDER), 0);
    lv_obj_set_style_pad_all(s_view.gear_badge, 0, 0);
    lv_obj_set_scrollable(s_view.gear_badge, false);
    lv_obj_set_clickable(s_view.gear_badge, false);

    for (uint8_t i = 0u; i < (uint8_t)SPEEDO_GEAR_COUNT; ++i) {
        int32_t hit_w  = (i == (uint8_t)SPEEDO_GEAR_D) ? gear_badge_size : (s_view.is_tall ? 26 : 20);
        lv_obj_t *gbtn = create_touch_hitbox(parent, hit_w, gear_badge_size);
        lv_obj_align(gbtn, LV_ALIGN_CENTER, get_gear_x_offset((speedo_gear_t)i),
                     s_view.dial_offset_y + s_view.gear_row_offset_y);
        lv_obj_set_ext_click_area(gbtn, 6);
        lv_obj_add_event_cb(gbtn, on_gear_widget_clicked, LV_EVENT_CLICKED, (void *)(uintptr_t)i);

        lv_obj_t *glbl = lv_label_create(gbtn);
        lv_label_set_text(glbl, k_gear_names[i]);
        lv_obj_center(glbl);

        s_view.gear_btns[i] = gbtn;
        s_view.gear_lbls[i] = glbl;
    }

    if (s_view.is_tall) {
        s_view.hint_lbl = lv_label_create(parent);
        lv_obj_set_style_text_color(s_view.hint_lbl, lv_color_hex(COL_HINT_TEXT), 0);
        lv_obj_align(s_view.hint_lbl, LV_ALIGN_BOTTOM_MID, 0, -10);
    } else {
        s_view.hint_lbl = NULL;
    }

    speedometer_ui_set_odometer(SPEEDO_DEFAULT_ODO_KM);
    speedometer_ui_set_speed(SPEEDO_DEFAULT_KMH);
    speedometer_ui_set_gear(SPEEDO_GEAR_D);
}

void speedometer_ui_set_speed(int32_t speed_kmh)
{
    char buf[16];
    if (speed_kmh < SPEEDO_MIN_KMH) speed_kmh = SPEEDO_MIN_KMH;
    if (speed_kmh > SPEEDO_MAX_KMH) speed_kmh = SPEEDO_MAX_KMH;

    if (s_view.speed_arc != NULL && lv_arc_get_value(s_view.speed_arc) != speed_kmh) {
        lv_arc_set_value(s_view.speed_arc, speed_kmh);
    }
    if (s_view.speed_lbl != NULL) {
        lv_snprintf(buf, sizeof(buf), "%d", (int)speed_kmh);
        lv_label_set_text(s_view.speed_lbl, buf);
    }
}

void speedometer_ui_set_odometer(uint32_t distance_km)
{
    char buf[16];
    if (s_view.odo_val_lbl != NULL) {
        lv_snprintf(buf, sizeof(buf), "%u", (unsigned)distance_km);
        lv_label_set_text(s_view.odo_val_lbl, buf);
        lv_obj_align(s_view.odo_val_lbl, LV_ALIGN_CENTER, -14, s_view.dial_offset_y + s_view.odo_offset_y);
    }
}

void speedometer_ui_set_gear(speedo_gear_t gear)
{
    if (gear >= SPEEDO_GEAR_COUNT) { gear = SPEEDO_GEAR_P; }

    if (s_view.gear_badge != NULL) {
        lv_obj_align(s_view.gear_badge, LV_ALIGN_CENTER, get_gear_x_offset(gear),
                     s_view.dial_offset_y + s_view.gear_row_offset_y);
    }

    for (uint8_t i = 0u; i < (uint8_t)SPEEDO_GEAR_COUNT; ++i) {
        if (s_view.gear_lbls[i] == NULL) { continue; }
        if (i == (uint8_t)gear) {
            lv_obj_set_style_text_font(s_view.gear_lbls[i], &lv_font_montserrat_20, 0);
            lv_obj_set_style_text_color(s_view.gear_lbls[i], lv_color_hex(COL_TEXT_WHITE), 0);
        } else {
            lv_obj_set_style_text_font(s_view.gear_lbls[i], LV_FONT_DEFAULT, 0);
            uint32_t col = (i == (uint8_t)SPEEDO_GEAR_P) ? COL_GEAR_IDLE_DIM :
                           (i == (uint8_t)SPEEDO_GEAR_N) ? COL_ODO_VALUE : COL_GEAR_INACTIVE;
            lv_obj_set_style_text_color(s_view.gear_lbls[i], lv_color_hex(col), 0);
        }
    }
}

void speedometer_ui_set_status_text(const char *status_txt)
{
    if (s_view.hint_lbl != NULL && status_txt != NULL) {
        lv_label_set_text(s_view.hint_lbl, status_txt);
    }
}

const char *speedometer_ui_gear_name(speedo_gear_t gear)
{
    return (gear < SPEEDO_GEAR_COUNT) ? k_gear_names[gear] : "?";
}
