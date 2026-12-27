#include "console_cmd.h"
#include "board.h"
#include <string.h>

static char    s_buf[64];
static uint8_t s_len = 0u;

static void run_line(const char *cmd)
{
    if (strcmp(cmd, "help") == 0) {
        board_console_write("Commands: help | led0 on | led0 off | led1 on | led1 off | buttons\r\n");
    } else if (strcmp(cmd, "led0 on") == 0) {
        board_led_set(0u, true);
        board_console_write("LED0 -> ON\r\n");
    } else if (strcmp(cmd, "led0 off") == 0) {
        board_led_set(0u, false);
        board_console_write("LED0 -> OFF\r\n");
    } else if (strcmp(cmd, "led1 on") == 0) {
        board_led_set(1u, true);
        board_console_write("LED1 -> ON\r\n");
    } else if (strcmp(cmd, "led1 off") == 0) {
        board_led_set(1u, false);
        board_console_write("LED1 -> OFF\r\n");
    } else if (strcmp(cmd, "buttons") == 0) {
        board_console_write("SW2: ");
        board_console_write(board_button_pressed(0u) ? "DOWN" : "UP");
        board_console_write(" | SW3: ");
        board_console_write(board_button_pressed(1u) ? "DOWN\r\n" : "UP\r\n");
    } else if (cmd[0] != '\0') {
        board_console_write("Unknown command. Type 'help'.\r\n");
    }
}

void console_cmd_init(void)
{
    s_len = 0u;
    board_console_write("\r\n[02_uart] Interactive Shell Ready (115200 8N1). Type 'help'.\r\n> ");
}

void console_cmd_step(void)
{
    uint8_t c = 0u;
    if (MSS_UART_get_rx(board_console_uart(), &c, 1u) == 0u) {
        return;
    }
    if (c == '\r' || c == '\n') {
        board_console_write("\r\n");
        s_buf[s_len] = '\0';
        run_line(s_buf);
        s_len = 0u;
        board_console_write("> ");
    } else if ((c == 0x08u || c == 0x7Fu) && s_len > 0u) {
        s_len--;
        board_console_write("\b \b");
    } else if (c >= ' ' && c <= '~' && s_len < (sizeof(s_buf) - 1u)) {
        s_buf[s_len++] = (char)c;
        MSS_UART_polled_tx(board_console_uart(), &c, 1u);
    }
}
