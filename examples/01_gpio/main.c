/**
 * @file main.c
 * @brief Example 01: GPIO Outputs, Button Polling & Hardware Edge Interrupt.
 */
#include "board.h"
#include "bus_io.h"
#include "m2sxxx.h"

static volatile uint32_t g_btn0_irqs = 0u;

void GPIO8_IRQHandler(void)
{
    g_btn0_irqs++;
    board_led_toggle(1u);
    MSS_GPIO_clear_irq(BOARD_BTN0_PIN);
}

int main(void)
{
    board_init();
    board_console_write("\r\n[01_gpio] SW2 IRQ toggles LED1 | Hold SW3 for fast LED0 blink\r\n");

    MSS_GPIO_config(BOARD_BTN0_PIN, MSS_GPIO_INPUT_MODE | MSS_GPIO_IRQ_EDGE_NEGATIVE);
    MSS_GPIO_clear_irq(BOARD_BTN0_PIN);
    MSS_GPIO_enable_irq(BOARD_BTN0_PIN);
    NVIC_EnableIRQ(BOARD_BTN0_IRQn);

    uint32_t seen = 0u;
    while (1) {
        board_led_toggle(0u);

        if (g_btn0_irqs != seen) {
            seen = g_btn0_irqs;
            board_console_write("[IRQ] SW2 edge -> LED1 toggled\r\n");
        }

        bus_delay_ms(board_button_pressed(1u) ? 100u : 400u);
    }
}
