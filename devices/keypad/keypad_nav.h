/**
 * @file keypad_nav.h
 * @brief Modular 1 ms Debounced SW2 & SW3 Hardware Button Navigation Driver (`dev::keypad`).
 */
#ifndef SDK_DEV_KEYPAD_NAV_H
#define SDK_DEV_KEYPAD_NAV_H

#include <stdbool.h>
#include <stdint.h>

#define KEYPAD_DEBOUNCE_MS      30u
#define KEYPAD_LONG_PRESS_MS    600u

typedef enum {
    KEY_EVT_NONE = 0,
    KEY_EVT_NEXT,       /* SW2 Short Tap  */
    KEY_EVT_PREV,       /* SW2 Long Hold  */
    KEY_EVT_SELECT,     /* SW3 Short Tap  */
    KEY_EVT_PAGE        /* SW3 Long Hold  */
} key_nav_event_t;

void            keypad_nav_init(void);
void            keypad_nav_tick_1ms(void);
key_nav_event_t keypad_nav_pop(void);
bool            keypad_nav_hold_progress(uint8_t *btn_idx, uint16_t *held_ms);

#endif /* SDK_DEV_KEYPAD_NAV_H */
