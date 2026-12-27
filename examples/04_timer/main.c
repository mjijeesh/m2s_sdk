/**
 * @file main.c
 * @brief Example 04: SysTick (1 ms Cooperative Scheduler) + MSS Timer 1 ISR.
 */
#include "board.h"
#include "m2sxxx.h"
#include "system_m2sxxx.h"
#include "mss_timer.h"

static volatile uint32_t g_ms_ticks  = 0u;
static volatile uint32_t g_tim1_irqs = 0u;

void SysTick_Handler(void)
{
    g_ms_ticks++;
}

void Timer1_IRQHandler(void)
{
    g_tim1_irqs++;
    board_led_toggle(1u);
    MSS_TIM1_clear_irq();
}

static void print_u32(uint32_t v)
{
    char tmp[12];
    uint8_t n = 0u;
    do {
        tmp[n++] = (char)('0' + (v % 10u));
        v /= 10u;
    } while (v > 0u);
    while (n > 0u) {
        uint8_t c = (uint8_t)tmp[--n];
        MSS_UART_polled_tx(board_console_uart(), &c, 1u);
    }
}

int main(void)
{
    board_init();

    (void)SysTick_Config(SystemCoreClock / 1000u);

    uint32_t pclk0 = (g_FrequencyPCLK0 != 0u) ? g_FrequencyPCLK0 : SystemCoreClock;
    MSS_TIM1_init(MSS_TIMER_PERIODIC_MODE);
    MSS_TIM1_load_immediate(pclk0 / 2u);
    MSS_TIM1_enable_irq();
    NVIC_EnableIRQ(Timer1_IRQn);
    MSS_TIM1_start();

    board_console_write("\r\n[04_timer] SysTick (1ms -> LED0 @ 250ms) + MSS_TIM1 (500ms -> LED1)\r\n");

    uint32_t t_led0 = 0u;
    uint32_t t_log  = 0u;

    while (1) {
        uint32_t now = g_ms_ticks;

        if ((now - t_led0) >= 250u) {
            t_led0 += 250u;
            board_led_toggle(0u);
        }
        if ((now - t_log) >= 1000u) {
            t_log += 1000u;
            board_console_write("ms=");
            print_u32(now);
            board_console_write(" | tim1_irqs=");
            print_u32(g_tim1_irqs);
            board_console_write("\r\n");
        }
    }
}
