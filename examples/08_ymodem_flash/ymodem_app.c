#include "ymodem_app.h"
#include "ymodem.h"
#include "board.h"
#include "bus_io.h"
#include <stdlib.h>
#include <string.h>

/* Default upload address in SST26VF064B (64 KB offset -> uniform 4 KB erase sectors!) */
#define DEFAULT_UPLOAD_ADDR     0x010000u

typedef struct {
    sst26_dev_t    *flash;
    uint32_t        base_addr;
    uint32_t        erased_until;
    ymodem_result_t last_file;
    bool            has_last_file;
} upload_ctx_t;

static volatile uint32_t s_ms_ticks = 0u;
static upload_ctx_t      s_ctx;
static char              s_line[96];
static uint8_t           s_pos = 0u;

void ymodem_app_tick_1ms(void)
{
    s_ms_ticks++;
}

/* --- Print Formatting Helpers (Zero printf bloat) ------------------------- */

static void put_hex8(uint8_t v)
{
    static const char h[] = "0123456789ABCDEF";
    char b[2] = { h[(v >> 4) & 0x0Fu], h[v & 0x0Fu] };
    MSS_UART_polled_tx(board_console_uart(), (const uint8_t *)b, 2u);
}

static void put_hex16(uint16_t v)
{
    put_hex8((uint8_t)(v >> 8));
    put_hex8((uint8_t)(v & 0xFFu));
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

/* --- YMODEM Transport & SST26 Storage Callbacks --------------------------- */

static bool uart_rx_byte_timeout(uint8_t *out_ch, uint32_t timeout_ms, void *ctx)
{
    (void)ctx;
    uint32_t start = s_ms_ticks;
    while (1) {
        if (MSS_UART_get_rx(board_console_uart(), out_ch, 1u) > 0u) {
            return true;
        }
        if ((s_ms_ticks - start) >= timeout_ms) {
            return false;
        }
    }
}

static void uart_tx_byte(uint8_t ch, void *ctx)
{
    (void)ctx;
    MSS_UART_polled_tx(board_console_uart(), &ch, 1u);
}

static bool ensure_flash_erased_range(upload_ctx_t *u, uint32_t start_addr, uint32_t end_addr)
{
    if (u->flash->info.capacity_bytes > 0u && end_addr > u->flash->info.capacity_bytes) {
        return false;
    }

    while (u->erased_until < end_addr) {
        uint32_t cur = u->erased_until;
        /* On SST26, < 0x10000 erases 64KB block in sst26_erase_sector_4k(); >= 0x10000 erases 4KB */
        uint32_t step = (u->flash->info.manufacturer_id == 0xBFu && cur < 0x10000u)
                        ? 0x10000u : SST26_SECTOR_SIZE_4K;
        uint32_t aligned = cur & ~(step - 1u);
        if (!sst26_erase_sector_4k(u->flash, aligned)) {
            return false;
        }
        u->erased_until = aligned + step;
    }
    (void)start_addr;
    return true;
}

static bool flash_on_begin(const char *filename, uint32_t file_size, void *ctx)
{
    upload_ctx_t *u = (upload_ctx_t *)ctx;
    (void)filename;

    /* Align erased frontier to start of target sector/block */
    uint32_t gran = (u->flash->info.manufacturer_id == 0xBFu && u->base_addr < 0x10000u)
                    ? 0x10000u : SST26_SECTOR_SIZE_4K;
    u->erased_until = u->base_addr & ~(gran - 1u);

    board_led_set(0u, false);
    board_led_set(1u, false);

    /* Pre-erase first sector immediately; remaining sectors erase incrementally on demand */
    uint32_t pre_end = u->base_addr + ((file_size > 0u && file_size < 4096u) ? file_size : 4096u);
    return ensure_flash_erased_range(u, u->base_addr, pre_end);
}

static bool flash_on_data(uint32_t offset, const uint8_t *data, uint32_t len, void *ctx)
{
    upload_ctx_t *u = (upload_ctx_t *)ctx;
    uint32_t dst_addr = u->base_addr + offset;

    if (!ensure_flash_erased_range(u, dst_addr, dst_addr + len)) {
        return false;
    }

    board_led_toggle(0u); /* Blink LED0 on every programmed packet */
    return sst26_write(u->flash, dst_addr, data, len);
}

static bool flash_on_end(uint32_t total_bytes, uint16_t crc16_file, void *ctx)
{
    (void)total_bytes;
    (void)crc16_file;
    (void)ctx;
    board_led_set(0u, true);
    return true;
}

/* --- Flash Readback Verification & Hexdump -------------------------------- */

static bool verify_stored_file(uint32_t base_addr, uint32_t size, uint16_t expected_crc, uint16_t *actual_crc)
{
    uint8_t  chunk[256];
    uint32_t rem = size;
    uint32_t cur = base_addr;
    uint16_t crc = 0x0000u;

    while (rem > 0u) {
        uint32_t n = (rem > sizeof(chunk)) ? sizeof(chunk) : rem;
        sst26_read(s_ctx.flash, cur, chunk, n);
        crc  = ymodem_crc16_ccitt(crc, chunk, n);
        cur += n;
        rem -= n;
    }

    if (actual_crc != NULL) {
        *actual_crc = crc;
    }
    return (crc == expected_crc);
}

static void hexdump_flash(uint32_t addr, uint32_t len)
{
    uint8_t row[16];
    if (len > 256u) {
        len = 256u;
    }
    for (uint32_t off = 0u; off < len; off += 16u) {
        uint32_t n = ((len - off) > 16u) ? 16u : (len - off);
        sst26_read(s_ctx.flash, addr + off, row, n);

        board_console_write("  0x");
        put_hex24(addr + off);
        board_console_write(": ");
        for (uint32_t i = 0u; i < 16u; ++i) {
            if (i < n) { put_hex8(row[i]); board_console_write(" "); }
            else       { board_console_write("   "); }
        }
        board_console_write(" |");
        for (uint32_t i = 0u; i < n; ++i) {
            char ch = (row[i] >= 0x20u && row[i] <= 0x7Eu) ? (char)row[i] : '.';
            MSS_UART_polled_tx(board_console_uart(), (const uint8_t *)&ch, 1u);
        }
        board_console_write("|\r\n");
    }
}

static void print_flash_and_file_info(void)
{
    sst26_info_t info;
    sst26_read_jedec_id(s_ctx.flash, &info);

    board_console_write("  Flash Part : ");
    board_console_write(info.part_number);
    board_console_write(" [JEDEC 0x");
    put_hex8(info.manufacturer_id);
    board_console_write(":0x");
    put_hex8(info.device_type);
    board_console_write(":0x");
    put_hex8(info.device_id);
    board_console_write("]\r\n");

    if (s_ctx.has_last_file) {
        board_console_write("  Last File  : '");
        board_console_write(s_ctx.last_file.filename);
        board_console_write("' @ 0x");
        put_hex24(s_ctx.base_addr);
        board_console_write(" (");
        put_u32(s_ctx.last_file.received_bytes);
        board_console_write(" bytes, CRC16=0x");
        put_hex16(s_ctx.last_file.file_crc16);
        board_console_write(")\r\n");
    } else {
        board_console_write("  Last File  : (none uploaded in this session)\r\n");
    }
}

static void run_ymodem_session(uint32_t dest_addr)
{
    if (s_ctx.flash->info.manufacturer_id == 0x00u || s_ctx.flash->info.manufacturer_id == 0xFFu) {
        board_console_write("  [ERROR] SST26 flash not detected on MSS_SPI0!\r\n");
        return;
    }

    s_ctx.base_addr = dest_addr;

    board_console_write("  Ready to receive YMODEM / YMODEM-1K file -> SST26 @ 0x");
    put_hex24(dest_addr);
    board_console_write("\r\n  >> In Tera Term: File -> Transfer -> YMODEM -> Send... (30s timeout)\r\n  ");

    const ymodem_io_t io = {
        .rx_byte  = uart_rx_byte_timeout,
        .tx_byte  = uart_tx_byte,
        .on_begin = flash_on_begin,
        .on_data  = flash_on_data,
        .on_end   = flash_on_end,
        .user_ctx = &s_ctx
    };

    ymodem_result_t res;
    ymodem_status_t st = ymodem_receive(&io, &res);

    /* Brief pause so terminal emulator closes its YMODEM dialog before we print summary */
    bus_delay_ms(250u);
    board_console_write("\r\n");

    if (st != YMODEM_OK) {
        board_led_set(0u, false);
        board_led_set(1u, true);
        board_console_write("  [YMODEM FAIL] Status: ");
        board_console_write(ymodem_status_str(st));
        board_console_write("\r\n");
        return;
    }

    s_ctx.last_file     = res;
    s_ctx.has_last_file = true;

    uint16_t flash_crc = 0u;
    bool crc_ok = verify_stored_file(dest_addr, res.received_bytes, res.file_crc16, &flash_crc);
    board_led_set(0u, crc_ok);
    board_led_set(1u, !crc_ok);

    board_console_write("  [YMODEM OK] Stored '");
    board_console_write(res.filename);
    board_console_write("'\r\n    Address   : 0x");
    put_hex24(dest_addr);
    board_console_write("\r\n    Size      : ");
    put_u32(res.received_bytes);
    board_console_write(" bytes (packets=");
    put_u32(res.packets_ok);
    board_console_write(", retries=");
    put_u32(res.retries);
    board_console_write(")\r\n    Verify    : Wire CRC16=0x");
    put_hex16(res.file_crc16);
    board_console_write(" | Flash CRC16=0x");
    put_hex16(flash_crc);
    board_console_write(crc_ok ? " [MATCH]\r\n" : " [MISMATCH!]\r\n");
}

/* --- CLI Command Dispatcher ----------------------------------------------- */

static void execute_cli(char *line)
{
    char *cmd = strtok(line, " \t");
    if (cmd == NULL) {
        return;
    }

    if (strcmp(cmd, "help") == 0) {
        board_console_write(
            "Commands:\r\n"
            "  rx [hex_addr]           Start YMODEM receive -> SST26 flash (default 0x010000)\r\n"
            "  info                    Show SST26 flash ID & last received file details\r\n"
            "  verify                  Re-verify last received file in SST26 via CRC-16\r\n"
            "  read <hex_addr> [len]   Hex + ASCII dump from SST26 (default 64, max 256)\r\n"
            "  erase <hex_addr>        Erase 4 KB sector (or 64 KB block < 0x10000)\r\n");
    } else if (strcmp(cmd, "info") == 0) {
        print_flash_and_file_info();
    } else if (strcmp(cmd, "rx") == 0) {
        char *a_tok = strtok(NULL, " \t");
        uint32_t addr = (a_tok != NULL) ? (uint32_t)strtoul(a_tok, NULL, 16) : DEFAULT_UPLOAD_ADDR;
        run_ymodem_session(addr);
    } else if (strcmp(cmd, "verify") == 0) {
        if (!s_ctx.has_last_file) {
            board_console_write("  No file uploaded yet. Run 'rx' first.\r\n");
            return;
        }
        uint16_t fcrc = 0u;
        bool ok = verify_stored_file(s_ctx.base_addr,
                                     s_ctx.last_file.received_bytes,
                                     s_ctx.last_file.file_crc16,
                                     &fcrc);
        board_console_write("  Flash Readback CRC16=0x");
        put_hex16(fcrc);
        board_console_write(ok ? " -> PASS (matches wire CRC)\r\n" : " -> FAIL!\r\n");
    } else if (strcmp(cmd, "read") == 0) {
        char *a_tok = strtok(NULL, " \t");
        char *l_tok = strtok(NULL, " \t");
        uint32_t addr = (a_tok != NULL) ? (uint32_t)strtoul(a_tok, NULL, 16) : s_ctx.base_addr;
        uint32_t len  = (l_tok != NULL) ? (uint32_t)strtoul(l_tok, NULL, 0)  : 64u;
        if (len == 0u) { len = 64u; }
        hexdump_flash(addr, len);
    } else if (strcmp(cmd, "erase") == 0) {
        char *a_tok = strtok(NULL, " \t");
        if (a_tok == NULL) {
            board_console_write("  Usage: erase <hex_addr>\r\n");
            return;
        }
        uint32_t addr = (uint32_t)strtoul(a_tok, NULL, 16);
        board_console_write("  Erasing sector @ 0x");
        put_hex24(addr);
        board_console_write(sst26_erase_sector_4k(s_ctx.flash, addr) ? " -> OK\r\n" : " -> TIMEOUT\r\n");
    } else {
        board_console_write("  Unknown command. Type 'help'.\r\n");
    }
}

void ymodem_app_init(sst26_dev_t *flash)
{
    memset(&s_ctx, 0, sizeof(s_ctx));
    s_ctx.flash     = flash;
    s_ctx.base_addr = DEFAULT_UPLOAD_ADDR;
    s_pos           = 0u;

    board_console_write("\r\n=== [08_ymodem_flash] YMODEM UART0 -> SST26 SPI Flash Loader ===\r\n");
    print_flash_and_file_info();
    board_console_write("Type 'rx' to start a YMODEM upload (or 'help' for commands).\r\nymodem> ");
}

void ymodem_app_poll(void)
{
    /* Shortcut: Pressing physical SW2 button on the Creative Board also starts YMODEM rx! */
    if (board_button_pressed(0u)) {
        bus_delay_ms(40u);
        if (board_button_pressed(0u)) {
            while (board_button_pressed(0u)) { ; }
            board_console_write("\r\n[SW2] Starting YMODEM receive @ default 0x010000...\r\n");
            run_ymodem_session(DEFAULT_UPLOAD_ADDR);
            board_console_write("ymodem> ");
            return;
        }
    }

    uint8_t c = 0u;
    if (MSS_UART_get_rx(board_console_uart(), &c, 1u) == 0u) {
        return;
    }

    if (c == '\r' || c == '\n') {
        board_console_write("\r\n");
        s_line[s_pos] = '\0';
        execute_cli(s_line);
        s_pos = 0u;
        board_console_write("ymodem> ");
    } else if ((c == 0x08u || c == 0x7Fu) && s_pos > 0u) {
        s_pos--;
        board_console_write("\b \b");
    } else if (c >= ' ' && c <= '~' && s_pos < (sizeof(s_line) - 1u)) {
        s_line[s_pos++] = (char)c;
        MSS_UART_polled_tx(board_console_uart(), &c, 1u);
    }
}
