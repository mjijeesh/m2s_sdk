#include "flash_console.h"
#include "board.h"
#include <stdlib.h>
#include <string.h>

#define SCRATCH_SECTOR_ADDR     0x7FF000u
#define TEST_PATTERN_LEN        256u

static char    s_cmd_buf[96];
static uint8_t s_cmd_len = 0u;

static void put_hex8(uint8_t v)
{
    static const char hex[] = "0123456789ABCDEF";
    char out[2] = { hex[(v >> 4) & 0x0Fu], hex[v & 0x0Fu] };
    MSS_UART_polled_tx(board_console_uart(), (const uint8_t *)out, 2u);
}

static void put_hex24(uint32_t v)
{
    put_hex8((uint8_t)((v >> 16) & 0xFFu));
    put_hex8((uint8_t)((v >> 8)  & 0xFFu));
    put_hex8((uint8_t)(v         & 0xFFu));
}

static void put_u32(uint32_t v)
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

static void print_jedec_summary(sst26_dev_t *flash)
{
    sst26_info_t info;
    sst26_read_jedec_id(flash, &info);

    board_console_write("  Part       : ");
    board_console_write(info.part_number);
    board_console_write("\r\n  JEDEC ID   : 0x");
    put_hex8(info.manufacturer_id);
    board_console_write(" 0x");
    put_hex8(info.device_type);
    board_console_write(" 0x");
    put_hex8(info.device_id);
    board_console_write("\r\n  Capacity   : ");
    put_u32(info.capacity_bytes / 1024u);
    board_console_write(" KB\r\n  Status/Cfg : SR=0x");
    put_hex8(sst26_read_status(flash));
    board_console_write(" CR=0x");
    put_hex8(sst26_read_config(flash));
    board_console_write("\r\n");
}

static void print_hexdump(const sst26_dev_t *flash, uint32_t addr, uint32_t len)
{
    uint8_t row[16];
    if (len > 256u) {
        len = 256u;
    }
    for (uint32_t off = 0u; off < len; off += 16u) {
        uint32_t chunk = ((len - off) > 16u) ? 16u : (len - off);
        sst26_read(flash, addr + off, row, chunk);

        board_console_write("  0x");
        put_hex24(addr + off);
        board_console_write(": ");

        for (uint32_t i = 0u; i < 16u; ++i) {
            if (i < chunk) {
                put_hex8(row[i]);
                board_console_write(" ");
            } else {
                board_console_write("   ");
            }
        }
        board_console_write(" |");
        for (uint32_t i = 0u; i < chunk; ++i) {
            char ch = (row[i] >= 0x20u && row[i] <= 0x7Eu) ? (char)row[i] : '.';
            MSS_UART_polled_tx(board_console_uart(), (const uint8_t *)&ch, 1u);
        }
        board_console_write("|\r\n");
    }
}

static bool run_sector_test(const sst26_dev_t *flash, uint32_t addr)
{
    uint8_t tx[TEST_PATTERN_LEN];
    uint8_t rx[TEST_PATTERN_LEN];

    board_console_write("[TEST] 1/3 Erasing 4 KB sector @ 0x");
    put_hex24(addr);
    board_console_write("... ");
    if (!sst26_erase_sector_4k(flash, addr)) {
        board_console_write("TIMEOUT!\r\n");
        return false;
    }

    sst26_read(flash, addr, rx, TEST_PATTERN_LEN);
    for (uint32_t i = 0u; i < TEST_PATTERN_LEN; ++i) {
        if (rx[i] != 0xFFu) {
            board_console_write("ERASE VERIFY FAILED!\r\n");
            return false;
        }
    }
    board_console_write("OK (all 0xFF)\r\n");

    for (uint32_t i = 0u; i < TEST_PATTERN_LEN; ++i) {
        tx[i] = (uint8_t)(i ^ 0xA5u);
    }

    board_console_write("[TEST] 2/3 Programming 256-byte pattern... ");
    if (!sst26_write(flash, addr, tx, TEST_PATTERN_LEN)) {
        board_console_write("TIMEOUT!\r\n");
        return false;
    }
    board_console_write("OK\r\n");

    board_console_write("[TEST] 3/3 Reading back & verifying 256 bytes... ");
    memset(rx, 0, sizeof(rx));
    sst26_read(flash, addr, rx, TEST_PATTERN_LEN);
    for (uint32_t i = 0u; i < TEST_PATTERN_LEN; ++i) {
        if (rx[i] != tx[i]) {
            board_console_write("MISMATCH at offset ");
            put_u32(i);
            board_console_write("!\r\n");
            return false;
        }
    }
    board_console_write("PASS!\r\n");
    return true;
}

bool flash_console_boot_test(sst26_dev_t *flash)
{
    board_console_write("\r\n=== [03_spi_flash] SST26 SPI0 NOR Flash Demo ===\r\n");
    print_jedec_summary(flash);

    if (flash->info.manufacturer_id == 0x00u || flash->info.manufacturer_id == 0xFFu) {
        board_console_write("[ERROR] No SPI Flash detected on MSS_SPI0 SS0!\r\n");
        board_led_set(1u, true);
        return false;
    }

    uint32_t test_addr = (flash->info.capacity_bytes >= SST26_SECTOR_SIZE_4K)
                         ? (flash->info.capacity_bytes - SST26_SECTOR_SIZE_4K)
                         : SCRATCH_SECTOR_ADDR;

    bool ok = run_sector_test(flash, test_addr);
    board_led_set(0u, ok);
    board_led_set(1u, !ok);

    board_console_write("\r\nInteractive Flash Shell Ready. Type 'help' for commands.\r\nflash> ");
    return ok;
}

static void dispatch_command(sst26_dev_t *flash, char *line)
{
    char *cmd = strtok(line, " \t");
    if (cmd == 0) {
        return;
    }

    if (strcmp(cmd, "help") == 0) {
        board_console_write(
            "Commands:\r\n"
            "  id                       Read JEDEC ID, capacity, SR & CR\r\n"
            "  bpr                      Dump 18-byte SST26 Block-Protection Register\r\n"
            "  unlock                   Issue SST26 Global Unlock (WREN + ULBPR 0x98)\r\n"
            "  read <hex_addr> [len]    Hex+ASCII dump (1..256 bytes, default 64)\r\n"
            "  erase <hex_addr>         Erase 4 KB sector containing <hex_addr>\r\n"
            "  write <hex_addr> <text>  Write ASCII text at <hex_addr>\r\n"
            "  test [hex_addr]          Run 4 KB erase + 256B write/verify test\r\n");
    } else if (strcmp(cmd, "id") == 0) {
        print_jedec_summary(flash);
    } else if (strcmp(cmd, "bpr") == 0) {
        uint8_t bpr[18];
        sst26_read_bpr(flash, bpr);
        board_console_write("  BPR[0..17]: ");
        for (uint8_t i = 0u; i < 18u; ++i) {
            put_hex8(bpr[i]);
            board_console_write(" ");
        }
        board_console_write("(all 00 = unlocked)\r\n");
    } else if (strcmp(cmd, "unlock") == 0) {
        sst26_global_unlock(flash);
        board_console_write("  Global Block-Protection Unlock (0x98) complete.\r\n");
    } else if (strcmp(cmd, "read") == 0) {
        char *a_tok = strtok(0, " \t");
        char *l_tok = strtok(0, " \t");
        if (a_tok == 0) {
            board_console_write("  Usage: read <hex_addr> [len]\r\n");
            return;
        }
        uint32_t addr = (uint32_t)strtoul(a_tok, 0, 16);
        uint32_t len  = (l_tok != 0) ? (uint32_t)strtoul(l_tok, 0, 0) : 64u;
        if (len == 0u) { len = 64u; }
        print_hexdump(flash, addr, len);
    } else if (strcmp(cmd, "erase") == 0) {
        char *a_tok = strtok(0, " \t");
        if (a_tok == 0) {
            board_console_write("  Usage: erase <hex_addr>\r\n");
            return;
        }
        uint32_t addr = (uint32_t)strtoul(a_tok, 0, 16) & ~(SST26_SECTOR_SIZE_4K - 1u);
        board_console_write("  Erasing sector @ 0x");
        put_hex24(addr);
        board_console_write(sst26_erase_sector_4k(flash, addr) ? " -> OK\r\n" : " -> TIMEOUT\r\n");
    } else if (strcmp(cmd, "write") == 0) {
        char *a_tok = strtok(0, " \t");
        char *text  = strtok(0, "");
        if (a_tok == 0 || text == 0) {
            board_console_write("  Usage: write <hex_addr> <text>\r\n");
            return;
        }
        while (*text == ' ') { text++; }
        uint32_t addr = (uint32_t)strtoul(a_tok, 0, 16);
        uint32_t len  = (uint32_t)strlen(text) + 1u;
        board_console_write(sst26_write(flash, addr, (const uint8_t *)text, len)
                            ? "  Write OK\r\n" : "  Write FAILED\r\n");
    } else if (strcmp(cmd, "test") == 0) {
        char *a_tok = strtok(0, " \t");
        uint32_t addr = (a_tok != 0)
                        ? ((uint32_t)strtoul(a_tok, 0, 16) & ~(SST26_SECTOR_SIZE_4K - 1u))
                        : SCRATCH_SECTOR_ADDR;
        bool ok = run_sector_test(flash, addr);
        board_led_set(0u, ok);
        board_led_set(1u, !ok);
    } else {
        board_console_write("  Unknown command. Type 'help'.\r\n");
    }
}

void flash_console_poll(sst26_dev_t *flash)
{
    uint8_t c = 0u;
    if (MSS_UART_get_rx(board_console_uart(), &c, 1u) == 0u) {
        return;
    }

    if (c == '\r' || c == '\n') {
        board_console_write("\r\n");
        s_cmd_buf[s_cmd_len] = '\0';
        dispatch_command(flash, s_cmd_buf);
        s_cmd_len = 0u;
        board_console_write("flash> ");
    } else if ((c == 0x08u || c == 0x7Fu) && s_cmd_len > 0u) {
        s_cmd_len--;
        board_console_write("\b \b");
    } else if (c >= ' ' && c <= '~' && s_cmd_len < (sizeof(s_cmd_buf) - 1u)) {
        s_cmd_buf[s_cmd_len++] = (char)c;
        MSS_UART_polled_tx(board_console_uart(), &c, 1u);
    }
}
