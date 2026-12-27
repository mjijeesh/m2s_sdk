#include "board.h"
#include "m2sxxx.h"
#include "system_m2sxxx.h"

extern uint32_t g_pfnVectors[];

static uint8_t s_btn_idle[2] = { 1u, 1u };

void board_init(void)
{
    SCB->VTOR = (uint32_t)g_pfnVectors;
    SYSREG->WDOG_CR = 0x00000000u;
    SystemCoreClockUpdate();
    __enable_irq();

    MSS_GPIO_init();

    MSS_GPIO_config(BOARD_LED0_PIN, MSS_GPIO_OUTPUT_MODE);
    MSS_GPIO_config(BOARD_LED1_PIN, MSS_GPIO_OUTPUT_MODE);
    MSS_GPIO_set_output(BOARD_LED0_PIN, 0u);
    MSS_GPIO_set_output(BOARD_LED1_PIN, 0u);

    MSS_GPIO_config(BOARD_BTN0_PIN, MSS_GPIO_INPUT_MODE);
    MSS_GPIO_config(BOARD_BTN1_PIN, MSS_GPIO_INPUT_MODE);

    uint32_t inputs = MSS_GPIO_get_inputs();
    s_btn_idle[0] = (uint8_t)((inputs >> BOARD_BTN0_PIN) & 1u);
    s_btn_idle[1] = (uint8_t)((inputs >> BOARD_BTN1_PIN) & 1u);

    MSS_UART_init(
        BOARD_CONSOLE_UART,
        BOARD_CONSOLE_BAUD,
        MSS_UART_DATA_8_BITS | MSS_UART_NO_PARITY | MSS_UART_ONE_STOP_BIT
    );
}

void board_led_set(uint8_t led_index, bool on)
{
    if (led_index == 0u) {
        MSS_GPIO_set_output(BOARD_LED0_PIN, on ? 1u : 0u);
    } else if (led_index == 1u) {
        MSS_GPIO_set_output(BOARD_LED1_PIN, on ? 1u : 0u);
    }
}

void board_led_toggle(uint8_t led_index)
{
    mss_gpio_id_t pin = (led_index == 0u) ? BOARD_LED0_PIN : BOARD_LED1_PIN;
    if (led_index > 1u) {
        return;
    }
    uint32_t cur = (MSS_GPIO_get_outputs() >> pin) & 1u;
    MSS_GPIO_set_output(pin, cur ? 0u : 1u);
}

bool board_button_pressed(uint8_t button_index)
{
    uint32_t inputs = MSS_GPIO_get_inputs();
    if (button_index == 0u) {
        return (((inputs >> BOARD_BTN0_PIN) & 1u) != s_btn_idle[0]);
    }
    if (button_index == 1u) {
        return (((inputs >> BOARD_BTN1_PIN) & 1u) != s_btn_idle[1]);
    }
    return false;
}

mss_uart_instance_t *board_console_uart(void)
{
    return BOARD_CONSOLE_UART;
}

void board_console_write(const char *str)
{
    if (str != 0) {
        MSS_UART_polled_tx_string(BOARD_CONSOLE_UART, (const uint8_t *)str);
    }
}
