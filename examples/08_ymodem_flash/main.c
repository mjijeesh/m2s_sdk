/**
 * @file main.c
 * @brief Example 08: YMODEM / YMODEM-1K File Loader to SST26 SPI0 NOR Flash.
 *
 * Clean modular composition of `dev::ymodem` + `dev::sst26`:
 *   - Type `rx [hex_addr]` (or press SW2) to stream any binary/image/firmware
 *     file from Tera Term / Minicom (`sb`) over MMUART0 directly into SST26 flash
 *   - Automatically erases required 4 KB sectors on the fly and performs a full
 *     readback CRC-16 verification upon completion (LED0 = Green on match)
 */
#include "board.h"
#include "m2sxxx.h"
#include "system_m2sxxx.h"
#include "sst26.h"
#include "ymodem_app.h"

static sst26_dev_t g_flash;

void SysTick_Handler(void)
{
    ymodem_app_tick_1ms();
}

int main(void)
{
    board_init();
    (void)SysTick_Config(SystemCoreClock / 1000u);

    (void)sst26_init(
        &g_flash,
        BOARD_FLASH_SPI,
        BOARD_FLASH_SPI_SS,
        BOARD_FLASH_SPI_CLK_DIV
    );

    ymodem_app_init(&g_flash);

    while (1) {
        ymodem_app_poll();
    }
}
