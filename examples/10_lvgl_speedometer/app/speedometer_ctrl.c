#include "speedometer_ctrl.h"
#include "speedometer_ui.h"
#include "lvgl_port.h"
#include "board.h"

#define SPEED_STEP_KMH      15
#define HIGH_SPEED_LED_KMH  120

typedef struct {
    int32_t       speed_kmh;
    uint32_t      odometer_km;
    uint32_t      dist_accum_m;
    speedo_gear_t active_gear;
    bool          auto_cruise;
    uint32_t      cruise_tick;
    bool          was_touching;
} speedo_ctrl_t;

static speedo_ctrl_t s_ctrl;

static void apply_speed(int32_t kmh)
{
    if (kmh < SPEEDO_MIN_KMH) kmh = SPEEDO_MIN_KMH;
    if (kmh > SPEEDO_MAX_KMH) kmh = SPEEDO_MAX_KMH;
    s_ctrl.speed_kmh = kmh;
    speedometer_ui_set_speed(kmh);
    board_led_set(0u, (kmh >= HIGH_SPEED_LED_KMH));
}

static void apply_gear(speedo_gear_t gear)
{
    if (gear >= SPEEDO_GEAR_COUNT) { gear = SPEEDO_GEAR_P; }
    s_ctrl.active_gear = gear;
    speedometer_ui_set_gear(gear);
    if (gear == SPEEDO_GEAR_P && !s_ctrl.auto_cruise) {
        apply_speed(0);
    }
    board_led_set(1u, (gear == SPEEDO_GEAR_D));
}

static void apply_auto_cruise(bool enable)
{
    s_ctrl.auto_cruise = enable;
    speedometer_ui_set_status_text(
        enable ? "CRUISE DEMO  (Drag arc or tap speed for Manual)"
               : "MANUAL MODE  (Drag arc | Tap P R N D | Tap speed: Demo)");
}

static void on_ui_speed_dragged(int32_t new_speed_kmh, void *ctx)
{
    (void)ctx;
    if (s_ctrl.auto_cruise) { apply_auto_cruise(false); }
    if (s_ctrl.active_gear == SPEEDO_GEAR_P && new_speed_kmh > 0) { apply_gear(SPEEDO_GEAR_D); }
    apply_speed(new_speed_kmh);
}

static void on_ui_gear_selected(speedo_gear_t gear, void *ctx)
{
    (void)ctx;
    char msg[48];
    apply_auto_cruise(false);
    apply_gear(gear);
    lv_snprintf(msg, sizeof(msg), "[GEAR] Shifted to '%s'\r\n", speedometer_ui_gear_name(gear));
    board_console_write(msg);
}

static void on_ui_center_tapped(void *ctx)
{
    (void)ctx;
    bool next = !s_ctrl.auto_cruise;
    if (next && s_ctrl.active_gear == SPEEDO_GEAR_P) { apply_gear(SPEEDO_GEAR_D); }
    apply_auto_cruise(next);
    board_console_write(next ? "[MODE] Auto-Cruise Demo ON\r\n" : "[MODE] Manual Control ON\r\n");
}

static void cluster_tick_cb(lv_timer_t *timer)
{
    (void)timer;

    if (s_ctrl.auto_cruise) {
        s_ctrl.cruise_tick++;
        if (s_ctrl.cruise_tick > 50u) {
            uint32_t t   = (s_ctrl.cruise_tick - 50u) % 240u;
            int32_t  tri = (t <= 120u) ? (int32_t)t : (int32_t)(240u - t);
            apply_speed(75 + tri);
        }
    }

    if (s_ctrl.speed_kmh > 0 &&
        s_ctrl.active_gear != SPEEDO_GEAR_P &&
        s_ctrl.active_gear != SPEEDO_GEAR_N) {
        s_ctrl.dist_accum_m += (uint32_t)s_ctrl.speed_kmh;
        if (s_ctrl.dist_accum_m >= 360u) {
            s_ctrl.dist_accum_m -= 360u;
            s_ctrl.odometer_km++;
            speedometer_ui_set_odometer(s_ctrl.odometer_km);
        }
    }

    key_nav_event_t evt;
    while ((evt = lvgl_port_pop_key()) != KEY_EVT_NONE) {
        switch (evt) {
            case KEY_EVT_NEXT:
                apply_auto_cruise(false);
                if (s_ctrl.active_gear == SPEEDO_GEAR_P) { apply_gear(SPEEDO_GEAR_D); }
                apply_speed((s_ctrl.speed_kmh + SPEED_STEP_KMH <= SPEEDO_MAX_KMH)
                            ? (s_ctrl.speed_kmh + SPEED_STEP_KMH) : 0);
                board_console_write("[KEY] SW2 Short -> Speed +15 km/h\r\n");
                break;
            case KEY_EVT_PREV:
                apply_auto_cruise(false);
                apply_speed((s_ctrl.speed_kmh >= SPEED_STEP_KMH)
                            ? (s_ctrl.speed_kmh - SPEED_STEP_KMH) : 0);
                board_console_write("[KEY] SW2 Long  -> Speed -15 km/h\r\n");
                break;
            case KEY_EVT_SELECT:
                apply_auto_cruise(false);
                apply_gear((speedo_gear_t)(((uint8_t)s_ctrl.active_gear + 1u) % (uint8_t)SPEEDO_GEAR_COUNT));
                board_console_write("[KEY] SW3 Short -> Next Gear\r\n");
                break;
            case KEY_EVT_PAGE:
                if (!s_ctrl.auto_cruise && s_ctrl.active_gear == SPEEDO_GEAR_P) { apply_gear(SPEEDO_GEAR_D); }
                apply_auto_cruise(!s_ctrl.auto_cruise);
                board_console_write("[KEY] SW3 Long  -> Toggled Auto-Cruise\r\n");
                break;
            default:
                break;
        }
    }

    int32_t tx = 0, ty = 0;
    bool pressed = lvgl_port_get_touch(&tx, &ty);
    if (pressed && !s_ctrl.was_touching) {
        char tlog[72];
        lv_snprintf(tlog, sizeof(tlog), "[TOUCH] X=%d Y=%d | Speed=%d km/h Gear=%s\r\n",
                    (int)tx, (int)ty, (int)s_ctrl.speed_kmh, speedometer_ui_gear_name(s_ctrl.active_gear));
        board_console_write(tlog);
    }
    s_ctrl.was_touching = pressed;
}

void speedometer_ctrl_init(void)
{
    s_ctrl = (speedo_ctrl_t){
        .speed_kmh   = SPEEDO_DEFAULT_KMH,
        .odometer_km = SPEEDO_DEFAULT_ODO_KM,
        .active_gear = SPEEDO_GEAR_D,
        .auto_cruise = true
    };

    const speedo_ui_callbacks_t cbs = {
        .on_speed_dragged = on_ui_speed_dragged,
        .on_gear_selected = on_ui_gear_selected,
        .on_center_tapped = on_ui_center_tapped
    };

    speedometer_ui_create(lv_screen_active(), LVGL_PORT_HOR_RES, LVGL_PORT_VER_RES, &cbs);
    apply_gear(SPEEDO_GEAR_D);
    apply_speed(SPEEDO_DEFAULT_KMH);
    apply_auto_cruise(true);

    lv_timer_create(cluster_tick_cb, 50u, NULL);
}
