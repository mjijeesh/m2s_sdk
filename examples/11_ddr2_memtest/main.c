/**
 * @file main.c
 * @brief Example 11: External 64 MB DDR2 (`0xA0000000`) Verification, HPDMA & Benchmark.
 *
 * Requires an MDDR-enabled FPGA design (e.g. `DESIGN=ili9488_maxtouch_ddr`) and
 * synced `drivers_config` (`make fpga-copy-fw DESIGN=ili9488_maxtouch_ddr`).
 * Flash to eNVM (`make flash APP=11_ddr2_memtest FRESH=1`) so `SystemInit()`
 * configures the MDDR controller from non-volatile eNVM prior to `main()`.
 */
#include "board.h"
#include "m2sxxx.h"
#include "system_m2sxxx.h"
#include "ddr_test.h"

void SysTick_Handler(void)
{
    ddr_test_tick_1ms();
}

int main(void)
{
    board_init();
    (void)SysTick_Config(SystemCoreClock / 1000u);

    (void)ddr_test_run_boot_suite();

    while (1) {
        ddr_test_console_poll();
    }
}
