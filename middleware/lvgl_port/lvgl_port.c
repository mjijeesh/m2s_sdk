#include "lvgl_port.h"
#include "board.h"
#include "bus_io.h"
#include "gfx.h"
#include "m2sxxx.h"
#include "system_m2sxxx.h"

#if defined(SDK_LVGL_DISP_HX8347D)
    #include "hx8347d.h"
#else
    #include "ili9488.h"
#endif

#if defined(SDK_LVGL_TOUCH_MAXTOUCH)
    #include "maxtouch.h"
#elif defined(SDK_LVGL_TOUCH_XPT2046)
    #include "xpt2046.h"
#endif

#ifndef LVGL_PORT_BUF_LINES
    #define LVGL_PORT_BUF_LINES     16u
#endif

/* 8-byte aligned partial render strip buffer in eSRAM (e.g. 320 * 16 * 2 = 10,240 B) */
static uint8_t __attribute__((aligned(8)))
    s_draw_buf[LVGL_PORT_HOR_RES * LVGL_PORT_BUF_LINES * 2u];

static const gfx_display_t *s_disp_hw   = NULL;
static lv_indev_t          *s_touch_dev = NULL;
static lv_indev_t          *s_key_dev   = NULL;
static lv_group_t          *s_key_group = NULL;

static int32_t              s_last_tx   = 0;
static int32_t              s_last_ty   = 0;
static bool                 s_touch_dn  = false;

static key_nav_event_t      s_app_evt   = KEY_EVT_NONE;
static uint32_t             s_lv_key    = 0u;
static bool                 s_send_rel  = false;

void SysTick_Handler(void)
{
    lv_tick_inc(1u);
    keypad_nav_tick_1ms();
}

static void disp_flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
    if (s_disp_hw != NULL && s_disp_hw->draw_bitmap != NULL) {
        uint16_t w = (uint16_t)(area->x2 - area->x1 + 1);
        uint16_t h = (uint16_t)(area->y2 - area->y1 + 1);
        s_disp_hw->draw_bitmap((uint16_t)area->x1, (uint16_t)area->y1,
                               w, h, (const uint16_t *)px_map);
    }
    lv_display_flush_ready(disp);
}

static void touch_read_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;
    gfx_touch_t pt = { 0u, 0u, false };

#if defined(SDK_LVGL_TOUCH_MAXTOUCH)
    if (maxtouch_read(&pt)) {
        if (pt.pressed) {
            s_last_tx = (int32_t)pt.x;
            s_last_ty = (int32_t)pt.y;
        }
        s_touch_dn = pt.pressed;
    }
#elif defined(SDK_LVGL_TOUCH_XPT2046)
    if (xpt2046_read(&pt) && pt.pressed) {
        s_last_tx  = (int32_t)pt.x;
        s_last_ty  = (int32_t)pt.y;
        s_touch_dn = true;
    } else {
        s_touch_dn = false;
    }
#else
    (void)pt;
#endif

    /* Always report last valid (X, Y) on release so LVGL never sees a jump to (0, 0) */
    data->point.x = s_last_tx;
    data->point.y = s_last_ty;
    data->state   = s_touch_dn ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

static void keypad_read_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;

    if (s_send_rel) {
        data->key   = s_lv_key;
        data->state = LV_INDEV_STATE_RELEASED;
        s_send_rel  = false;
        return;
    }

    /* When no LVGL focus group is attached, leave all button events in keypad_nav_pop() */
    if (s_key_group == NULL) {
        data->state = LV_INDEV_STATE_RELEASED;
        return;
    }

    key_nav_event_t evt = keypad_nav_pop();
    if (evt == KEY_EVT_NEXT) {
        s_lv_key    = LV_KEY_NEXT;
        s_send_rel  = true;
        data->key   = s_lv_key;
        data->state = LV_INDEV_STATE_PRESSED;
    } else if (evt == KEY_EVT_PREV) {
        s_lv_key    = LV_KEY_PREV;
        s_send_rel  = true;
        data->key   = s_lv_key;
        data->state = LV_INDEV_STATE_PRESSED;
    } else if (evt == KEY_EVT_SELECT) {
        s_lv_key    = LV_KEY_ENTER;
        s_send_rel  = true;
        data->key   = s_lv_key;
        data->state = LV_INDEV_STATE_PRESSED;
    } else {
        if (evt == KEY_EVT_PAGE) {
            s_app_evt = KEY_EVT_PAGE;
        }
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

lv_display_t *lvgl_port_init(void)
{
    keypad_nav_init();

#if defined(SDK_LVGL_DISP_HX8347D)
    s_disp_hw = hx8347d_init();
#else
    s_disp_hw = ili9488_init();
#endif

#if defined(SDK_LVGL_TOUCH_MAXTOUCH)
    (void)maxtouch_init(s_disp_hw->width, s_disp_hw->height);
#elif defined(SDK_LVGL_TOUCH_XPT2046)
    xpt2046_init();
#endif

    lv_init();
    (void)SysTick_Config(SystemCoreClock / 1000u);

    lv_display_t *disp = lv_display_create(s_disp_hw->width, s_disp_hw->height);
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565);
    lv_display_set_flush_cb(disp, disp_flush_cb);
    lv_display_set_buffers(disp, s_draw_buf, NULL, sizeof(s_draw_buf),
                           LV_DISPLAY_RENDER_MODE_PARTIAL);

#if !defined(SDK_LVGL_TOUCH_NONE)
    s_touch_dev = lv_indev_create();
    lv_indev_set_type(s_touch_dev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_display(s_touch_dev, disp);
    lv_indev_set_read_cb(s_touch_dev, touch_read_cb);
#endif

    s_key_dev = lv_indev_create();
    lv_indev_set_type(s_key_dev, LV_INDEV_TYPE_KEYPAD);
    lv_indev_set_display(s_key_dev, disp);
    lv_indev_set_read_cb(s_key_dev, keypad_read_cb);

    return disp;
}

void lvgl_port_bind_focus_group(lv_group_t *group)
{
    s_key_group = group;
    if (s_key_dev != NULL && group != NULL) {
        lv_indev_set_group(s_key_dev, group);
    }
}

key_nav_event_t lvgl_port_pop_key(void)
{
    if (s_app_evt != KEY_EVT_NONE) {
        key_nav_event_t e = s_app_evt;
        s_app_evt = KEY_EVT_NONE;
        return e;
    }
    if (s_key_group == NULL) {
        return keypad_nav_pop();
    }
    return KEY_EVT_NONE;
}

bool lvgl_port_get_touch(int32_t *x, int32_t *y)
{
    if (x != NULL) { *x = s_last_tx; }
    if (y != NULL) { *y = s_last_ty; }
    return s_touch_dn;
}

void lvgl_port_task_handler(void)
{
    uint32_t t0      = lv_tick_get();
    uint32_t wait_ms = lv_timer_handler();

    if (wait_ms > 12u) {
        wait_ms = 12u;
    } else if (wait_ms == 0u) {
        wait_ms = 1u;
    }

    bus_delay_ms(wait_ms);
    if (lv_tick_get() == t0) {
        lv_tick_inc(wait_ms);
    }
}
