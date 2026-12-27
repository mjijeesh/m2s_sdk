/**
 * @file main.c
 * @brief Example 03: SST26 SPI0 NOR Flash Self-Test & Interactive Shell.
 */
#include "board.h"
#include "sst26.h"
#include "flash_console.h"

static sst26_dev_t g_sst26;

int main(void)
{
    board_init();

    (void)sst26_init(
        &g_sst26,
        BOARD_FLASH_SPI,
        BOARD_FLASH_SPI_SS,
        BOARD_FLASH_SPI_CLK_DIV
    );

    (void)flash_console_boot_test(&g_sst26);

    while (1) {
        flash_console_poll(&g_sst26);
    }
}
