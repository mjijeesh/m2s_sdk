/**
 * @file main.c
 * @brief Example 12: eNVM Bootloader for UART YMODEM / SST26 Flash -> 64 MB DDR2 Execution.
 */
#include "board.h"
#include "m2sxxx.h"
#include "system_m2sxxx.h"
#include "sst26.h"
#include "bootloader.h"

static sst26_dev_t g_flash;

void SysTick_Handler(void)
{
    bootloader_tick_1ms();
}

int main(void)
{
    board_init();
    (void)SysTick_Config(SystemCoreClock / 1000u);

    (void)sst26_init(&g_flash, BOARD_FLASH_SPI, BOARD_FLASH_SPI_SS, BOARD_FLASH_SPI_CLK_DIV);
    bootloader_init(&g_flash);

    while (1) {
        bootloader_poll();
    }
}