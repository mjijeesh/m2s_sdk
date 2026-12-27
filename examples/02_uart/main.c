/**
 * @file main.c
 * @brief Example 02: Clean Entry Point for Modular UART Command Console.
 */
#include "board.h"
#include "console_cmd.h"

int main(void)
{
    board_init();
    console_cmd_init();

    while (1) {
        console_cmd_step();
    }
}
