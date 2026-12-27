#include "keypad_nav.h"
#include "board.h"

#define EVT_RING_SIZE   8u
#define EVT_RING_MASK   (EVT_RING_SIZE - 1u)

typedef struct {
    uint8_t         btn_index;
    uint8_t         integrator;
    uint8_t         cooldown_ms;
    uint16_t        hold_ms;
    bool            stable_down;
    bool            long_fired;
    key_nav_event_t short_evt;
    key_nav_event_t long_evt;
} btn_filter_t;

static btn_filter_t     s_btns[2];
static volatile bool    s_ready = false;
static volatile uint8_t s_q[EVT_RING_SIZE];
static volatile uint8_t s_head  = 0u;
static volatile uint8_t s_tail  = 0u;

static void push_evt(key_nav_event_t evt)
{
    uint8_t next = (uint8_t)((s_head + 1u) & EVT_RING_MASK);
    if (next != s_tail) {
        s_q[s_head] = (uint8_t)evt;
        s_head = next;
    }
}

void keypad_nav_init(void)
{
    s_ready = false;
    s_head  = 0u;
    s_tail  = 0u;

    s_btns[0] = (btn_filter_t){
        .btn_index = 0u,
        .short_evt = KEY_EVT_NEXT,
        .long_evt  = KEY_EVT_PREV
    };
    s_btns[1] = (btn_filter_t){
        .btn_index = 1u,
        .short_evt = KEY_EVT_SELECT,
        .long_evt  = KEY_EVT_PAGE
    };
    s_ready = true;
}

void keypad_nav_tick_1ms(void)
{
    if (!s_ready) {
        return;
    }

    for (uint8_t i = 0u; i < 2u; ++i) {
        btn_filter_t *b = &s_btns[i];

        if (b->cooldown_ms > 0u) {
            b->cooldown_ms--;
        }

        if (board_button_pressed(b->btn_index)) {
            if (b->integrator < KEYPAD_DEBOUNCE_MS) {
                b->integrator++;
            }
            if (b->integrator >= KEYPAD_DEBOUNCE_MS && !b->stable_down && b->cooldown_ms == 0u) {
                b->stable_down = true;
                b->hold_ms     = 0u;
                b->long_fired  = false;
            }
        } else {
            if (b->integrator > 0u) {
                b->integrator--;
            }
            if (b->integrator == 0u && b->stable_down) {
                b->stable_down = false;
                b->cooldown_ms = KEYPAD_DEBOUNCE_MS;
                if (!b->long_fired) {
                    push_evt(b->short_evt);
                }
                b->hold_ms = 0u;
            }
        }

        if (b->stable_down && !b->long_fired) {
            if (b->hold_ms < 60000u) {
                b->hold_ms++;
            }
            if (b->hold_ms >= KEYPAD_LONG_PRESS_MS) {
                b->long_fired = true;
                push_evt(b->long_evt);
            }
        }
    }
}

key_nav_event_t keypad_nav_pop(void)
{
    if (s_tail == s_head) {
        return KEY_EVT_NONE;
    }
    key_nav_event_t e = (key_nav_event_t)s_q[s_tail];
    s_tail = (uint8_t)((s_tail + 1u) & EVT_RING_MASK);
    return e;
}

bool keypad_nav_hold_progress(uint8_t *btn_idx, uint16_t *held_ms)
{
    for (uint8_t i = 0u; i < 2u; ++i) {
        if (s_btns[i].stable_down) {
            if (btn_idx != 0) { *btn_idx = s_btns[i].btn_index; }
            if (held_ms != 0) { *held_ms = s_btns[i].hold_ms; }
            return true;
        }
    }
    return false;
}
