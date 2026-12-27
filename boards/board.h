/**
 * @file board.h
 * @brief Clean, Minimal Board Support Interface (On-Board Resources Only).
 */
#ifndef SDK_BOARD_H
#define SDK_BOARD_H

#include <stdbool.h>
#include <stdint.h>
#include "board_pins.h"
#include "mss_uart.h"

void board_init(void);

void board_led_set(uint8_t led_index, bool on);
void board_led_toggle(uint8_t led_index);

bool board_button_pressed(uint8_t button_index);

mss_uart_instance_t *board_console_uart(void);
void board_console_write(const char *str);

#endif /* SDK_BOARD_H */
