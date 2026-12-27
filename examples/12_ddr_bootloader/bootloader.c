#include "bootloader.h"
#include "ymodem.h"
#include "board.h"
#include "bus_io.h"
#include "m2sxxx.h"
#include "sys_config.h"
#include <stdlib.h>
#include <string.h>

static volatile uint32_t s_ms_ticks = 0u;
static sst26_dev_t      *s_flash    = NULL;
static uint32_t          s_cur_baud = BOARD_CONSOLE_BAUD;

static bool              s_ram_valid = false;
static uint32_t          s_ram_size  = 0u;
static uint16_t          s_ram_crc16 = 0u;
static char              s_ram_name[52];

static char              s_cmd[96];
static uint8_t           s_cmd_len = 0u;

void bootloader_tick_1ms(void)
{
    s_ms_ticks++;
}

/* --- Zero-Bloat Console Formatting Helpers -------------------------------- */

static void put_ch(char c)
{
    uint8_t b = (uint8_t)c;
    MSS_UART_polled_tx(board_console_uart(), &b, 1u);
}

static void put_hex8(uint8_t v)
{
    static const char h[] = "0123456789ABCDEF";
    char out[2] = { h[(v >> 4) & 0x0Fu], h[v & 0x0Fu] };
    MSS_UART_polled_tx(board_console_uart(), (const uint8_t *)out, 2u);
}

static void put_hex16(uint16_t v)
{
    put_hex8((uint8_t)(v >> 8));
    put_hex8((uint8_t)(v & 0xFFu));
}

static void put_hex32(uint32_t v)
{
    put_hex16((uint16_t)(v >> 16));
    put_hex16((uint16_t)(v & 0xFFFFu));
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
        put_ch(tmp[--n]);
    }
}

static bool mddr_is_ready(void)
{
    /* SmartFusion2 DDRC_SR operating_mode is in bits [6:4] (0x0010 = Normal) */
    return ((MDDR->core.ddrc.DDRC_SR & 0x007Fu) != 0u);
}


/* --- Vector Table Sanity Check (Expects MEM=ddr image at 0xA0000000) ------ */

static bool validate_ddr_vector_table(uint32_t size_bytes, uint32_t *out_sp, uint32_t *out_pc)
{
    if (size_bytes < 256u) {
        return false;
    }
    uint32_t sp = *(const volatile uint32_t *)(BL_DDR_LOAD_ADDR + 0u);
    uint32_t pc = *(const volatile uint32_t *)(BL_DDR_LOAD_ADDR + 4u);

    /* Stack pointer must fall in 64 KB eSRAM (0x20000000..0x20010000) or DDR data (0xA2000000..0xA4000000) */
    bool sp_ok = ((sp >= 0x20000400u && sp <= 0x20010000u) ||
                  (sp >= 0xA2000400u && sp <= 0xA4000000u)) && ((sp & 3u) == 0u);

    /* Reset_Handler must be a Thumb address (bit 0 == 1) inside remapped DDR code region (0x00000000..0x01FFFFFF) */
    bool pc_ok = ((pc & 1u) == 1u) && ((pc & ~1u) >= 0x00000080u) && ((pc & ~1u) < size_bytes);

    if (out_sp != NULL) { *out_sp = sp; }
    if (out_pc != NULL) { *out_pc = pc; }
    return (sp_ok && pc_ok);
}

/* --- eSRAM-Resident Remap & Jump Trampoline ------------------------------- *
 * Placed in `.data.ramfunc` (matched by `*(.data.*)` in the eNVM linker script)
 * so GNU as gives it a proper executable ("ax") section with full DWARF debug
 * info, while startup_m2sxxx.S copies it to eSRAM (0x2000xxxx) automatically!
 * -------------------------------------------------------------------------- */
//__attribute__((section(".data.ramfunc"), noinline, used))
typedef void (*remap_jump_fn_t)(uint32_t app_sp, uint32_t app_pc);

__attribute__((noinline, used))
static void envm_remap_ddr_and_jump(uint32_t app_sp, uint32_t app_pc)
{
    /* 1. Drain DDR Bridge write buffers */
    while ((SYSREG->DDRB_BUF_EMPTY_SR & 1u) == 0u) {
        ;
    }

    /* 2. Disable & flush SmartFusion2 MSS Cache Controller before swapping 0x00000000 */
    uint32_t prev_cc = SYSREG->CC_CR;
    SYSREG->CC_CR    = 0u;
    SYSREG->FLUSH_CR = 1u;
    SYSREG->FLUSH_CR = 0u;

    /* 3. Unmap eSRAM and eNVM from 0x00000000, then map 64 MB DDR2 to 0x00000000.
     *    Safe because our PC is executing in physical eNVM (0x6000xxxx)! */
    SYSREG->ESRAM_CR           = 0u;
    SYSREG->ENVM_REMAP_BASE_CR = 0u;
    SYSREG->DDR_CR             = 1u;
    __DSB();
    __ISB();

    /* 4. Enable MSS Cache Controller so DDR2 code fetches at 0x00000000 are cached! */
    SYSREG->CC_CR = prev_cc | 1u;
    __DSB();
    __ISB();

    /* 5. Point VTOR to 0x00000000, load MSP & branch to DDR2 Reset_Handler */
    SCB->VTOR = 0x00000000u;
    __DSB();
    __ISB();

    __asm volatile (
        "msr msp, %0     \n"
        "mov r0, #0      \n"
        "msr control, r0 \n"
        "dsb             \n"
        "isb             \n"
        "bx  %1          \n"
        :
        : "r"(app_sp), "r"(app_pc)
        : "r0", "memory"
    );

    while (1) { ; }
}
static void boot_into_ddr_application(void)
{
    uint32_t sp = 0u, pc = 0u;
    if (!s_ram_valid || !validate_ddr_vector_table(s_ram_size, &sp, &pc)) {
        board_console_write("  [ERROR] No valid MEM=ddr image in DDR2 @ 0xA0000000!\r\n"
                            "          Make sure you compiled the app with 'MEM=ddr' (preset m2s025-ddr).\r\n");
        board_console_write("          Read SP=0x");
        put_hex32(sp);
        board_console_write(" PC=0x");
        put_hex32(pc);
        board_console_write("\r\n");
        return;
    }

    board_console_write("  [BOOT] Jumping to DDR2 app '");
    board_console_write(s_ram_name);
    board_console_write("' (");
    put_u32(s_ram_size);
    board_console_write(" bytes, SP=0x");
    put_hex32(sp);
    board_console_write(", Entry=0x");
    put_hex32(pc);
    board_console_write(")...\r\n\r\n");

    /* Wait for UART0 TX FIFO & shift register to drain completely */
    while ((MSS_UART_get_tx_status(board_console_uart()) & MSS_UART_TEMT) == 0u) {
        ;
    }
    bus_delay_ms(10u);

    __disable_irq();
    SysTick->CTRL = 0u;
    SysTick->LOAD = 0u;
    SysTick->VAL  = 0u;

    for (uint32_t i = 0u; i < 8u; ++i) {
        NVIC->ICER[i] = 0xFFFFFFFFu;
        NVIC->ICPR[i] = 0xFFFFFFFFu;
    }
    __DSB();
    __ISB();

   /* Branch into physical eNVM alias (0x6000xxxx) before unmapping 0x00000000 */
    remap_jump_fn_t phys_envm_jump =
        (remap_jump_fn_t)((uintptr_t)&envm_remap_ddr_and_jump | 0x60000000u);
    phys_envm_jump(sp, pc);
}

/* --- YMODEM -> Direct DDR2 (0xA0000000) Stream Callbacks ------------------ */

static bool ym_rx_byte(uint8_t *out_ch, uint32_t timeout_ms, void *ctx)
{
    (void)ctx;
    uint32_t t0 = s_ms_ticks;
    while (1) {
        if (MSS_UART_get_rx(board_console_uart(), out_ch, 1u) > 0u) {
            return true;
        }
        if ((s_ms_ticks - t0) >= timeout_ms) {
            return false;
        }
    }
}

static void ym_tx_byte(uint8_t ch, void *ctx)
{
    (void)ctx;
    MSS_UART_polled_tx(board_console_uart(), &ch, 1u);
}

static bool ym_ddr_begin(const char *filename, uint32_t file_size, void *ctx)
{
    (void)filename;
    (void)ctx;
    if (file_size > BL_DDR_CODE_MAX_BYTES) {
        return false;
    }
    s_ram_valid = false;
    board_led_set(0u, false);
    board_led_set(1u, false);
    return true;
}

static bool ym_ddr_data(uint32_t offset, const uint8_t *data, uint32_t len, void *ctx)
{
    (void)ctx;
    if ((offset + len) > BL_DDR_CODE_MAX_BYTES) {
        return false;
    }
    memcpy((void *)(BL_DDR_LOAD_ADDR + offset), data, len);
    __DSB();
    board_led_toggle(0u);
    return true;
}

static bool ym_ddr_end(uint32_t total_bytes, uint16_t crc16_file, void *ctx)
{
    (void)total_bytes;
    (void)crc16_file;
    (void)ctx;
    board_led_set(0u, true);
    return true;
}

static bool receive_ymodem_to_ddr(bool auto_run_after_rx)
{
    if (!mddr_is_ready()) {
        board_console_write("  [ERROR] MDDR is not initialized! Program DESIGN=ili9488_maxtouch_ddr & sync drivers_config.\r\n");
        return false;
    }

    board_console_write("  Waiting for YMODEM (.bin built with MEM=ddr) @ ");
    put_u32(s_cur_baud);
    board_console_write(" baud -> DDR2 0xA0000000...\r\n"
                        "  >> Tera Term: File -> Transfer -> YMODEM -> Send... (30s timeout)\r\n  ");

    const ymodem_io_t io = {
        .rx_byte  = ym_rx_byte,
        .tx_byte  = ym_tx_byte,
        .on_begin = ym_ddr_begin,
        .on_data  = ym_ddr_data,
        .on_end   = ym_ddr_end,
        .user_ctx = NULL
    };

    ymodem_result_t res;
    ymodem_status_t st = ymodem_receive(&io, &res);
    bus_delay_ms(250u);
    board_console_write("\r\n");

    if (st != YMODEM_OK) {
        board_led_set(0u, false);
        board_led_set(1u, true);
        board_console_write("  [YMODEM FAIL] ");
        board_console_write(ymodem_status_str(st));
        board_console_write("\r\n");
        return false;
    }

    /* Compute readback CRC-16 directly from DDR2 */
    uint16_t ddr_crc = ymodem_crc16_ccitt(0x0000u, (const uint8_t *)BL_DDR_LOAD_ADDR, res.received_bytes);
    uint32_t sp = 0u, pc = 0u;
    bool vec_ok = validate_ddr_vector_table(res.received_bytes, &sp, &pc);
    bool crc_ok = (ddr_crc == res.file_crc16);

    strncpy(s_ram_name, res.filename, sizeof(s_ram_name) - 1u);
    s_ram_name[sizeof(s_ram_name) - 1u] = '\0';
    s_ram_size  = res.received_bytes;
    s_ram_crc16 = ddr_crc;
    s_ram_valid = (crc_ok && vec_ok);

    board_led_set(0u, s_ram_valid);
    board_led_set(1u, !s_ram_valid);

    board_console_write("  [RX DONE] '");
    board_console_write(s_ram_name);
    board_console_write("' -> ");
    put_u32(s_ram_size);
    board_console_write(" bytes | CRC16=0x");
    put_hex16(ddr_crc);
    board_console_write(crc_ok ? " [CRC OK]" : " [CRC MISMATCH!]");
    board_console_write(vec_ok ? " [VECTOR OK]\r\n" : " [INVALID MEM=ddr VECTORS!]\r\n");

    if (s_ram_valid && auto_run_after_rx) {
        /* If user switched to high-speed baud for upload, restore 115200 note if app expects 115200 */
        if (s_cur_baud != BOARD_CONSOLE_BAUD) {
            board_console_write("  (Note: App will re-init UART0 to 115200 baud on boot.)\r\n");
        }
        boot_into_ddr_application();
    }
    return s_ram_valid;
}

/* --- Persistent SST26 SPI0 Flash Staging Slot (Up to 7 MB App!) ----------- */

static bool read_flash_slot_header(bl_image_hdr_t *hdr)
{
    if (s_flash == NULL || s_flash->info.manufacturer_id == 0x00u || s_flash->info.manufacturer_id == 0xFFu) {
        return false;
    }
    sst26_read(s_flash, BL_FLASH_SLOT_HDR_ADDR, (uint8_t *)hdr, sizeof(*hdr));
    return (hdr->magic == BL_IMAGE_MAGIC &&
            hdr->size_bytes >= 256u &&
            hdr->size_bytes <= BL_FLASH_SLOT_MAX_BYTES);
}

static bool save_ddr_image_to_spi_flash(void)
{
    if (!s_ram_valid) {
        board_console_write("  [ERROR] Load a valid DDR2 image first via 'stage' (YMODEM without immediate jump).\r\n");
        return false;
    }
    if (s_flash == NULL || s_flash->info.manufacturer_id == 0x00u || s_flash->info.manufacturer_id == 0xFFu) {
        board_console_write("  [ERROR] SST26 SPI0 flash not detected.\r\n");
        return false;
    }
    if (s_ram_size > BL_FLASH_SLOT_MAX_BYTES) {
        board_console_write("  [ERROR] Image exceeds 7 MB SPI flash slot.\r\n");
        return false;
    }

    board_console_write("  Saving '");
    board_console_write(s_ram_name);
    board_console_write("' (");
    put_u32(s_ram_size);
    board_console_write(" bytes) to SST26 SPI0 flash @ 0x100000 ");

    /* Erase header sector */
    if (!sst26_erase_sector_4k(s_flash, BL_FLASH_SLOT_HDR_ADDR)) {
        board_console_write("-> ERASE FAIL!\r\n");
        return false;
    }

    /* Erase & program payload in 4 KB sectors */
    const uint8_t *src = (const uint8_t *)BL_DDR_LOAD_ADDR;
    for (uint32_t off = 0u; off < s_ram_size; off += SST26_SECTOR_SIZE_4K) {
        uint32_t chunk = ((s_ram_size - off) > SST26_SECTOR_SIZE_4K) ? SST26_SECTOR_SIZE_4K : (s_ram_size - off);
        if (!sst26_erase_sector_4k(s_flash, BL_FLASH_SLOT_DATA_ADDR + off) ||
            !sst26_write(s_flash, BL_FLASH_SLOT_DATA_ADDR + off, &src[off], chunk)) {
            board_console_write("-> WRITE FAIL!\r\n");
            return false;
        }
        if ((off & 0xFFFFu) == 0u) {
            put_ch('.');
        }
    }

    bl_image_hdr_t hdr;
    memset(&hdr, 0, sizeof(hdr));
    hdr.magic      = BL_IMAGE_MAGIC;
    hdr.size_bytes = s_ram_size;
    hdr.crc16      = s_ram_crc16;
    strncpy(hdr.filename, s_ram_name, sizeof(hdr.filename) - 1u);

    if (!sst26_write(s_flash, BL_FLASH_SLOT_HDR_ADDR, (const uint8_t *)&hdr, sizeof(hdr))) {
        board_console_write("-> HEADER WRITE FAIL!\r\n");
        return false;
    }

    board_console_write(" OK! (Auto-boots on reset unless SW2/key pressed)\r\n");
    return true;
}

static bool load_spi_flash_slot_to_ddr(bool boot_now)
{
    bl_image_hdr_t hdr;
    if (!read_flash_slot_header(&hdr)) {
        board_console_write("  No saved DDR2 image found in SST26 flash @ 0x100000.\r\n");
        return false;
    }
    if (!mddr_is_ready()) {
        board_console_write("  [ERROR] MDDR controller is not active!\r\n");
        return false;
    }

    board_console_write("  Loading '");
    board_console_write(hdr.filename);
    board_console_write("' (");
    put_u32(hdr.size_bytes);
    board_console_write(" bytes) from SST26 flash -> DDR2 0xA0000000... ");

    sst26_read(s_flash, BL_FLASH_SLOT_DATA_ADDR, (uint8_t *)BL_DDR_LOAD_ADDR, hdr.size_bytes);
    __DSB();

    uint16_t crc = ymodem_crc16_ccitt(0x0000u, (const uint8_t *)BL_DDR_LOAD_ADDR, hdr.size_bytes);
    bool vec_ok  = validate_ddr_vector_table(hdr.size_bytes, NULL, NULL);
    if (crc != hdr.crc16 || !vec_ok) {
        board_console_write("CRC/VECTOR FAIL!\r\n");
        return false;
    }

    strncpy(s_ram_name, hdr.filename, sizeof(s_ram_name) - 1u);
    s_ram_name[sizeof(s_ram_name) - 1u] = '\0';
    s_ram_size  = hdr.size_bytes;
    s_ram_crc16 = crc;
    s_ram_valid = true;
    board_console_write("OK (CRC16=0x");
    put_hex16(crc);
    board_console_write(")\r\n");

    if (boot_now) {
        boot_into_ddr_application();
    }
    return true;
}

/* --- Boot Banner, Auto-Boot Countdown & CLI Shell ------------------------- */

static void print_status(void)
{
    bl_image_hdr_t hdr;
    board_console_write("  MDDR Status : ");
    board_console_write(mddr_is_ready() ? "READY (64 MB @ 0xA0000000)\r\n" : "NOT ACTIVE!\r\n");
    board_console_write("  UART0 Baud  : ");
    put_u32(s_cur_baud);
    board_console_write("\r\n  DDR2 Buffer : ");
    if (s_ram_valid) {
        board_console_write("'");
        board_console_write(s_ram_name);
        board_console_write("' (");
        put_u32(s_ram_size);
        board_console_write(" B, CRC16=0x");
        put_hex16(s_ram_crc16);
        board_console_write(")\r\n");
    } else {
        board_console_write("(empty)\r\n");
    }
    board_console_write("  SST26 Slot  : ");
    if (read_flash_slot_header(&hdr)) {
        board_console_write("'");
        board_console_write(hdr.filename);
        board_console_write("' (");
        put_u32(hdr.size_bytes);
        board_console_write(" B, CRC16=0x");
        put_hex16(hdr.crc16);
        board_console_write(")\r\n");
    } else {
        board_console_write("(empty)\r\n");
    }
}

void bootloader_init(sst26_dev_t *flash)
{
    s_flash    = flash;
    s_cur_baud = BOARD_CONSOLE_BAUD;
    s_cmd_len  = 0u;

    board_console_write("\r\n============================================================\r\n"
                        "  [12_ddr_bootloader] SmartFusion2 UART -> 64 MB DDR2 Loader\r\n"
                        "  SW3 = Start YMODEM Upload & Run | Hold SW2 = Skip AutoBoot\r\n"
                        "============================================================\r\n");
    print_status();

    /* Auto-boot saved SST26 image if present and SW2 is not held */
    bl_image_hdr_t hdr;
    if (mddr_is_ready() && read_flash_slot_header(&hdr) && !board_button_pressed(0u)) {
        board_console_write("\r\n  Auto-booting saved image '");
        board_console_write(hdr.filename);
        board_console_write("' in 3s (press any key or SW2 to cancel)... ");

        bool aborted = false;
        for (uint8_t sec = 3u; sec > 0u && !aborted; --sec) {
            put_u32(sec);
            put_ch(' ');
            uint32_t t0 = s_ms_ticks;
            while ((s_ms_ticks - t0) < 1000u) {
                uint8_t ch = 0u;
                if (MSS_UART_get_rx(board_console_uart(), &ch, 1u) > 0u || board_button_pressed(0u)) {
                    aborted = true;
                    break;
                }
            }
        }
        board_console_write("\r\n");
        if (!aborted) {
            (void)load_spi_flash_slot_to_ddr(true);
        } else {
            board_console_write("  Auto-boot cancelled.\r\n");
        }
    }

    board_console_write("\r\nType 'rx' (or press SW3) to upload & run a MEM=ddr .bin, or 'help'.\r\nboot> ");
}

static void exec_command(char *line)
{
    char *cmd = strtok(line, " \t");
    if (cmd == NULL) {
        return;
    }

    if (strcmp(cmd, "help") == 0) {
        board_console_write(
            "Commands:\r\n"
            "  rx                    Receive MEM=ddr .bin via YMODEM -> DDR2 & boot immediately\r\n"
            "  stage                 Receive MEM=ddr .bin via YMODEM -> DDR2 without booting yet\r\n"
            "  go                    Boot the currently staged image in DDR2\r\n"
            "  save                  Save staged DDR2 image to SST26 SPI0 flash (auto-boots on reset)\r\n"
            "  fboot                 Load saved image from SST26 SPI0 flash -> DDR2 & boot\r\n"
            "  ferase                Clear saved auto-boot header in SST26 SPI0 flash\r\n"
            "  baud <rate>           Switch UART0 baud (115200, 230400, 460800, 921600) for fast upload\r\n"
            "  info                  Show MDDR, staged DDR2 image & SST26 flash slot status\r\n");
    } else if (strcmp(cmd, "rx") == 0) {
        (void)receive_ymodem_to_ddr(true);
    } else if (strcmp(cmd, "stage") == 0) {
        (void)receive_ymodem_to_ddr(false);
    } else if (strcmp(cmd, "go") == 0 || strcmp(cmd, "boot") == 0) {
        boot_into_ddr_application();
    } else if (strcmp(cmd, "save") == 0) {
        (void)save_ddr_image_to_spi_flash();
    } else if (strcmp(cmd, "fboot") == 0) {
        (void)load_spi_flash_slot_to_ddr(true);
    } else if (strcmp(cmd, "ferase") == 0) {
        if (s_flash != NULL && sst26_erase_sector_4k(s_flash, BL_FLASH_SLOT_HDR_ADDR)) {
            board_console_write("  Cleared saved auto-boot slot in SST26 flash.\r\n");
        }
    } else if (strcmp(cmd, "baud") == 0) {
        char *b_tok = strtok(NULL, " \t");
        uint32_t rate = (b_tok != NULL) ? (uint32_t)strtoul(b_tok, NULL, 10) : 0u;
        if (rate != 115200u && rate != 230400u && rate != 460800u && rate != 921600u) {
            board_console_write("  Usage: baud <115200|230400|460800|921600>\r\n");
            return;
        }
        board_console_write("  Switching UART0 to ");
        put_u32(rate);
        board_console_write(" baud now — update your terminal baud rate & press Enter!\r\n");
        while ((MSS_UART_get_tx_status(board_console_uart()) & MSS_UART_TEMT) == 0u) { ; }
        bus_delay_ms(20u);
        s_cur_baud = rate;
        MSS_UART_init(board_console_uart(), rate,
                      MSS_UART_DATA_8_BITS | MSS_UART_NO_PARITY | MSS_UART_ONE_STOP_BIT);
    } else if (strcmp(cmd, "info") == 0 || strcmp(cmd, "status") == 0) {
        print_status();
    } else {
        board_console_write("  Unknown command. Type 'help'.\r\n");
    }
}

void bootloader_poll(void)
{
    /* Physical SW3 button shortcut -> immediate YMODEM receive & boot! */
    if (board_button_pressed(1u)) {
        bus_delay_ms(35u);
        if (board_button_pressed(1u)) {
            while (board_button_pressed(1u)) { ; }
            board_console_write("\r\n[SW3] Starting YMODEM upload -> DDR2 & Run...\r\n");
            (void)receive_ymodem_to_ddr(true);
            board_console_write("boot> ");
            return;
        }
    }

    uint8_t c = 0u;
    if (MSS_UART_get_rx(board_console_uart(), &c, 1u) == 0u) {
        return;
    }

    if (c == '\r' || c == '\n') {
        board_console_write("\r\n");
        s_cmd[s_cmd_len] = '\0';
        exec_command(s_cmd);
        s_cmd_len = 0u;
        board_console_write("boot> ");
    } else if ((c == 0x08u || c == 0x7Fu) && s_cmd_len > 0u) {
        s_cmd_len--;
        board_console_write("\b \b");
    } else if (c >= ' ' && c <= '~' && s_cmd_len < (sizeof(s_cmd) - 1u)) {
        s_cmd[s_cmd_len++] = (char)c;
        MSS_UART_polled_tx(board_console_uart(), &c, 1u);
    }
}