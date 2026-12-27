#include "ddr_test.h"
#include "board.h"
#include "m2sxxx.h"
#include "mss_hpdma.h"
#include "sys_config.h"
#include <stdlib.h>
#include <string.h>

#define HPDMA_BUF_WORDS         1024u               /* 4 KB eSRAM scratch buffer */
#define HPDMA_BUF_BYTES         (HPDMA_BUF_WORDS * 4u)
#define BENCH_HPDMA_CHUNK       65536u              /* 64 KB per HPDMA burst */

static volatile uint32_t s_ms_ticks = 0u;
static uint32_t __attribute__((aligned(8))) s_sram_tx[HPDMA_BUF_WORDS];
static uint32_t __attribute__((aligned(8))) s_sram_rx[HPDMA_BUF_WORDS];

static uint32_t s_detected_bytes = 0u;
static char     s_cmd_buf[96];
static uint8_t  s_cmd_len = 0u;

void ddr_test_tick_1ms(void)
{
    s_ms_ticks++;
}

/* --- Lightweight UART Formatting Helpers (Zero printf bloat) -------------- */

static void put_ch(char c)
{
    uint8_t b = (uint8_t)c;
    MSS_UART_polled_tx(board_console_uart(), &b, 1u);
}

static void put_hex8(uint8_t v)
{
    static const char hex[] = "0123456789ABCDEF";
    char out[2] = { hex[(v >> 4) & 0x0Fu], hex[v & 0x0Fu] };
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

/* --- Stage 1: MDDR Controller & PHY Status Check -------------------------- */

static bool check_mddr_ready(void)
{
    uint16_t ddrc_sr = (uint16_t)(MDDR->core.ddrc.DDRC_SR & 0xFFFFu);
    uint16_t mode_cr = (uint16_t)(MDDR->core.ddrc.MODE_CR & 0xFFFFu);
    uint16_t dll_sr  = (uint16_t)(MDDR->core.phy.MASTER_DLL_SR & 0xFFFFu);
    uint8_t op_mode = (uint8_t)((ddrc_sr >> 4) & 0x07u);

    board_console_write("  MDDR Config Macro : MSS_SYS_MDDR_CONFIG_BY_CORTEX=");
    put_u32(MSS_SYS_MDDR_CONFIG_BY_CORTEX);
    board_console_write("\r\n  Controller Status : DDRC_SR=0x");
    put_hex16(ddrc_sr);
    board_console_write(" (op_mode=");
    put_u32(op_mode);
    board_console_write(op_mode == 1u ? " NORMAL" : (op_mode == 0u ? " INIT/OFF" : " OTHER"));
    board_console_write(") | MODE_CR=0x");
    put_hex16(mode_cr);
    board_console_write(" | PHY_DLL_SR=0x");
    put_hex16(dll_sr);
    board_console_write("\r\n  Cache / Remap     : CC_CR=0x");
    put_hex32(SYSREG->CC_CR);
    board_console_write(" | DDR_CR=0x");
    put_hex32(SYSREG->DDR_CR);
    board_console_write("\r\n");

    if (ddrc_sr == 0u) {
        board_console_write(
            "\r\n  [FAIL] MDDR controller is NOT active (DDRC_SR == 0x0000)!\r\n"
            "         1. Program the DDR2 FPGA design: make fpga-program DESIGN=ili9488_maxtouch_ddr\r\n"
            "         2. Sync exported drivers_config: make fpga-copy-fw DESIGN=ili9488_maxtouch_ddr\r\n"
            "         3. Flash firmware to eNVM      : make flash APP=11_ddr2_memtest DDR=1 FRESH=1\r\n");
        return false;
    }
    return true;
}

/* --- Stage 2: Data Bus Walking-1s & Walking-0s (32-bit / Dual 16-bit Beat) - */

static bool test_data_bus(uint32_t base_addr)
{
    volatile uint32_t *p0 = (volatile uint32_t *)base_addr;
    volatile uint32_t *p1 = (volatile uint32_t *)(base_addr + 4u);

    board_console_write("[1/6] Data Bus Walking 1s/0s (DQ[15:0] x 2 beats)... ");

    for (uint8_t bit = 0u; bit < 32u; ++bit) {
        uint32_t pat  = (1u << bit);
        uint32_t inv  = ~pat;

        /* Write complement to adjacent word to discharge bus capacitance */
        *p0 = pat;
        *p1 = inv;
        __DSB();

        uint32_t r0 = *p0;
        uint32_t r1 = *p1;
        if (r0 != pat || r1 != inv) {
            board_console_write("FAIL at bit ");
            put_u32(bit);
            board_console_write(" (wrote 0x");
            put_hex32(pat);
            board_console_write(", read 0x");
            put_hex32(r0);
            board_console_write(")\r\n");
            return false;
        }
    }

    board_console_write("PASS\r\n");
    return true;
}

/* --- Stage 3: Address Bus Power-of-Two Aliasing & Capacity Probe ---------- */

static bool test_address_bus_and_size(uint32_t base_addr, uint32_t max_bytes, uint32_t *out_bytes)
{
    volatile uint32_t *base = (volatile uint32_t *)base_addr;
    const uint32_t pattern  = 0xAAAAAAAAu;
    const uint32_t antipat  = 0x55555555u;

    board_console_write("[2/6] Address Bus Aliasing (A0..A25, BA0..BA2)..... ");

    /* Seed base and every power-of-two word offset with background pattern */
    base[0] = pattern;
    for (uint32_t off = 4u; off < max_bytes; off <<= 1) {
        *(volatile uint32_t *)(base_addr + off) = pattern;
    }
    __DSB();

    /* Check if writing antipat to base[0] aliases onto any address line */
    base[0] = antipat;
    __DSB();

    uint32_t detected = max_bytes;
    for (uint32_t off = 4u; off < max_bytes; off <<= 1) {
        uint32_t val = *(volatile uint32_t *)(base_addr + off);
        if (val != pattern) {
            if (val == antipat && off >= (8u * 1024u * 1024u)) {
                /* Wrapped cleanly at chip density boundary */
                detected = off;
                break;
            }
            board_console_write("FAIL (stuck high at offset 0x");
            put_hex32(off);
            board_console_write(")\r\n");
            return false;
        }
    }
    base[0] = pattern;

    /* Check each power-of-two offset against base[0] and all other power-of-two offsets */
    for (uint32_t test_off = 4u; test_off < detected; test_off <<= 1) {
        volatile uint32_t *target = (volatile uint32_t *)(base_addr + test_off);
        *target = antipat;
        __DSB();

        if (base[0] != pattern) {
            board_console_write("FAIL (offset 0x");
            put_hex32(test_off);
            board_console_write(" aliased to base)\r\n");
            return false;
        }
        for (uint32_t off = 4u; off < detected; off <<= 1) {
            if (off != test_off && (*(volatile uint32_t *)(base_addr + off) != pattern)) {
                board_console_write("FAIL (offset 0x");
                put_hex32(test_off);
                board_console_write(" aliased to 0x");
                put_hex32(off);
                board_console_write(")\r\n");
                return false;
            }
        }
        *target = pattern;
    }

    if (out_bytes != NULL) {
        *out_bytes = detected;
    }

    board_console_write("PASS (");
    put_u32(detected / (1024u * 1024u));
    board_console_write(" MB non-aliasing)\r\n");
    return true;
}

/* --- Stage 4: Byte & Half-Word Data Mask (UDM / LDM) Granularity Test ----- */

static bool test_byte_halfword_masks(uint32_t base_addr)
{
    volatile uint32_t *w32 = (volatile uint32_t *)(base_addr + 0x100u);
    volatile uint16_t *w16 = (volatile uint16_t *)(base_addr + 0x100u);
    volatile uint8_t  *w8  = (volatile uint8_t  *)(base_addr + 0x100u);

    board_console_write("[3/6] Byte/Halfword Write Mask (LDM / UDM lanes)... ");

    *w32 = 0x11223344u;
    __DSB();

    /* Mutate individual bytes without disturbing neighboring bytes */
    w8[0] = 0xAAu;
    __DSB();
    if (*w32 != 0x112233AAu) { goto fail; }

    w8[1] = 0xBBu;
    __DSB();
    if (*w32 != 0x1122BBAAu) { goto fail; }

    w8[2] = 0xCCu;
    __DSB();
    if (*w32 != 0x11CCBBAAu) { goto fail; }

    w8[3] = 0xDDu;
    __DSB();
    if (*w32 != 0xDDCCBBAAu) { goto fail; }

    /* Mutate 16-bit halfwords */
    w16[0] = 0xCAFEu;
    __DSB();
    if (*w32 != 0xDDCCCAFEu) { goto fail; }

    w16[1] = 0xBEEFu;
    __DSB();
    if (*w32 != 0xBEEFCAFEu) { goto fail; }

    board_console_write("PASS\r\n");
    return true;

fail:
    board_console_write("FAIL (read 0x");
    put_hex32(*w32);
    board_console_write(" — check MDDR_DM_RDQS[1:0])\r\n");
    return false;
}

/* --- Stage 5: Address-Unique LFSR + Inverted March Sweep ------------------ */

static inline uint32_t addr_hash(uint32_t addr, uint32_t seed)
{
    uint32_t x = addr ^ seed;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return x;
}

static bool test_lfsr_march_region(uint32_t base_addr, uint32_t size_bytes, bool verbose_progress)
{
    volatile uint32_t *mem = (volatile uint32_t *)base_addr;
    uint32_t words         = size_bytes / 4u;
    const uint32_t seed    = 0x9E3779B9u;
    uint32_t step_words    = (4u * 1024u * 1024u) / 4u; /* Progress dot every 4 MB */

    /* Pass 1: Ascending write of address-unique PRNG values */
    for (uint32_t i = 0u; i < words; ++i) {
        uint32_t a = base_addr + (i << 2);
        mem[i] = addr_hash(a, seed);
        if (verbose_progress && i > 0u && (i % step_words) == 0u) {
            put_ch('.');
        }
    }
    __DSB();

    /* Pass 2: Ascending verify of Pass 1 + immediate write of bitwise inverse */
    for (uint32_t i = 0u; i < words; ++i) {
        uint32_t a   = base_addr + (i << 2);
        uint32_t exp = addr_hash(a, seed);
        uint32_t got = mem[i];
        if (got != exp) {
            board_console_write("FAIL Pass 1 @ 0x");
            put_hex32(a);
            board_console_write(" (exp 0x");
            put_hex32(exp);
            board_console_write(", got 0x");
            put_hex32(got);
            board_console_write(")\r\n");
            return false;
        }
        mem[i] = ~exp;
        if (verbose_progress && i > 0u && (i % step_words) == 0u) {
            put_ch('+');
        }
    }
    __DSB();

    /* Pass 3: Descending verify of bitwise inverse */
    for (uint32_t k = words; k > 0u; --k) {
        uint32_t i   = k - 1u;
        uint32_t a   = base_addr + (i << 2);
        uint32_t exp = ~addr_hash(a, seed);
        uint32_t got = mem[i];
        if (got != exp) {
            board_console_write("FAIL Pass 2 @ 0x");
            put_hex32(a);
            board_console_write(" (exp 0x");
            put_hex32(exp);
            board_console_write(", got 0x");
            put_hex32(got);
            board_console_write(")\r\n");
            return false;
        }
    }

    return true;
}

/* --- Stage 6: Hardware HPDMA eSRAM <-> DDR2 Burst Verification ------------ */

static bool wait_hpdma_done(uint32_t timeout_ms)
{
    uint32_t t0 = s_ms_ticks;
    while (1) {
        hpdma_status_t st = MSS_HPDMA_get_transfer_status();
        if (st == HPDMA_COMPLETED) {
            return true;
        }
        if (st != HPDMA_IN_PROGRESS) {
            return false;
        }
        if ((s_ms_ticks - t0) > timeout_ms) {
            MSS_HPDMA_abort();
            return false;
        }
    }
}

static bool test_hpdma_burst(uint32_t ddr_addr)
{
    board_console_write("[5/6] MSS HPDMA Burst (4 KB eSRAM <-> DDR2 DMA).... ");

    for (uint32_t i = 0u; i < HPDMA_BUF_WORDS; ++i) {
        s_sram_tx[i] = 0xA5000000u ^ (i * 0x01010101u) ^ ddr_addr;
        s_sram_rx[i] = 0x00000000u;
    }

    MSS_HPDMA_init();

    /* Note: In Microchip's mss_hpdma driver:
     *   HPDMA_TO_DDR   (0): src_addr = AHB/eSRAM, dest_addr = DDR (0xA0000000+)
     *   HPDMA_FROM_DDR (1): src_addr = DDR (0xA0000000+), dest_addr = AHB/eSRAM
     */
    MSS_HPDMA_start((uint32_t)s_sram_tx, ddr_addr, HPDMA_BUF_BYTES, HPDMA_TO_DDR);
    if (!wait_hpdma_done(250u)) {
        board_console_write("FAIL (HPDMA_TO_DDR timeout/error)\r\n");
        return false;
    }

    MSS_HPDMA_start(ddr_addr, (uint32_t)s_sram_rx, HPDMA_BUF_BYTES, HPDMA_FROM_DDR);
    if (!wait_hpdma_done(250u)) {
        board_console_write("FAIL (HPDMA_FROM_DDR timeout/error)\r\n");
        return false;
    }

    for (uint32_t i = 0u; i < HPDMA_BUF_WORDS; ++i) {
        if (s_sram_rx[i] != s_sram_tx[i]) {
            board_console_write("FAIL (data mismatch at word ");
            put_u32(i);
            board_console_write(")\r\n");
            return false;
        }
    }

    board_console_write("PASS\r\n");
    return true;
}

/* --- Stage 7: CPU vs. HPDMA Throughput Benchmark -------------------------- */

static void run_bandwidth_benchmark(uint32_t base_addr, uint32_t total_bytes)
{
    volatile uint32_t *p = (volatile uint32_t *)base_addr;
    uint32_t words       = total_bytes / 4u;
    uint32_t mb          = total_bytes / (1024u * 1024u);

    board_console_write("[6/6] Bandwidth Benchmark (");
    put_u32(mb);
    board_console_write(" MB @ 0x");
    put_hex32(base_addr);
    board_console_write("):\r\n");

    /* 1. CPU 32-bit Sequential Write */
    uint32_t t0 = s_ms_ticks;
    for (uint32_t i = 0u; i < words; i += 4u) {
        p[i + 0u] = 0x12345678u;
        p[i + 1u] = 0x9ABCDEF0u;
        p[i + 2u] = 0x0FEDCBA9u;
        p[i + 3u] = 0x87654321u;
    }
    __DSB();
    uint32_t dt_cpu_wr = s_ms_ticks - t0;
    if (dt_cpu_wr == 0u) { dt_cpu_wr = 1u; }

    /* 2. CPU 32-bit Sequential Read */
    uint32_t acc = 0u;
    t0 = s_ms_ticks;
    for (uint32_t i = 0u; i < words; i += 4u) {
        acc ^= p[i + 0u];
        acc ^= p[i + 1u];
        acc ^= p[i + 2u];
        acc ^= p[i + 3u];
    }
    uint32_t dt_cpu_rd = s_ms_ticks - t0;
    if (dt_cpu_rd == 0u) { dt_cpu_rd = 1u; }
    (void)acc;

    /* 3. HPDMA Write (64 KB bursts from eSRAM/eNVM into DDR2) */
    MSS_HPDMA_init();
    t0 = s_ms_ticks;
    for (uint32_t off = 0u; off < total_bytes; off += HPDMA_BUF_BYTES) {
        MSS_HPDMA_start((uint32_t)s_sram_tx, base_addr + off, HPDMA_BUF_BYTES, HPDMA_TO_DDR);
        if (!wait_hpdma_done(250u)) { break; }
    }
    uint32_t dt_dma_wr = s_ms_ticks - t0;
    if (dt_dma_wr == 0u) { dt_dma_wr = 1u; }

    /* 4. HPDMA Read (DDR2 -> eSRAM) */
    t0 = s_ms_ticks;
    for (uint32_t off = 0u; off < total_bytes; off += HPDMA_BUF_BYTES) {
        MSS_HPDMA_start(base_addr + off, (uint32_t)s_sram_rx, HPDMA_BUF_BYTES, HPDMA_FROM_DDR);
        if (!wait_hpdma_done(250u)) { break; }
    }
    uint32_t dt_dma_rd = s_ms_ticks - t0;
    if (dt_dma_rd == 0u) { dt_dma_rd = 1u; }

    uint32_t kb = total_bytes / 1024u;
    board_console_write("      CPU 32-bit Write : ");
    put_u32((kb * 1000u) / (dt_cpu_wr * 1024u));
    board_console_write(" MB/s (");
    put_u32(dt_cpu_wr);
    board_console_write(" ms)\r\n      CPU 32-bit Read  : ");
    put_u32((kb * 1000u) / (dt_cpu_rd * 1024u));
    board_console_write(" MB/s (");
    put_u32(dt_cpu_rd);
    board_console_write(" ms)\r\n      MSS HPDMA Write  : ");
    put_u32((kb * 1000u) / (dt_dma_wr * 1024u));
    board_console_write(" MB/s (");
    put_u32(dt_dma_wr);
    board_console_write(" ms)\r\n      MSS HPDMA Read   : ");
    put_u32((kb * 1000u) / (dt_dma_rd * 1024u));
    board_console_write(" MB/s (");
    put_u32(dt_dma_rd);
    board_console_write(" ms)\r\n");
}

/* --- Boot Self-Test Entry Point ------------------------------------------- */

bool ddr_test_run_boot_suite(void)
{
    board_console_write("\r\n============================================================\r\n"
                        "  [11_ddr2_memtest] SmartFusion2 64 MB DDR2 Test & Benchmark\r\n"
                        "  Target Window : 0xA0000000 .. 0xA3FFFFFF (16-bit MDDR)\r\n"
                        "============================================================\r\n");

    board_led_set(0u, false);
    board_led_set(1u, false);

    if (!check_mddr_ready()) {
        board_led_set(1u, true);
        board_console_write("\r\nddr> ");
        return false;
    }

    bool ok = true;
    ok = ok && test_data_bus(DDR2_BASE_ADDR);
    ok = ok && test_address_bus_and_size(DDR2_BASE_ADDR, DDR2_MAX_SIZE_BYTES, &s_detected_bytes);
    ok = ok && test_byte_halfword_masks(DDR2_BASE_ADDR);

    if (ok) {
        board_console_write("[4/6] LFSR + Inverse March (1 MB @ 0xA0000000)..... ");
        uint32_t t0 = s_ms_ticks;
        ok = test_lfsr_march_region(DDR2_BASE_ADDR, DDR2_QUICK_SIZE_BYTES, false);
        if (ok) {
            board_console_write("PASS (");
            put_u32(s_ms_ticks - t0);
            board_console_write(" ms)\r\n");
        }
    }

    ok = ok && test_hpdma_burst(DDR2_BASE_ADDR + 0x00100000u);

    if (ok) {
        run_bandwidth_benchmark(DDR2_BASE_ADDR, DDR2_BENCH_SIZE_BYTES);
        board_console_write("\r\n>>> [RESULT] BOOT DDR2 SELF-TEST PASSED! (LED0 = ON)\r\n"
                            "    Type 'full' (or press SW2) to test all 64 MB, or 'help' for commands.\r\n");
    } else {
        board_console_write("\r\n>>> [RESULT] DDR2 SELF-TEST FAILED! (LED1 = ON)\r\n");
    }

    board_led_set(0u, ok);
    board_led_set(1u, !ok);
    board_console_write("ddr> ");
    return ok;
}

/* --- Interactive UART Diagnostics Shell ----------------------------------- */

static void hexdump_ddr(uint32_t addr, uint32_t len)
{
    if (len > 256u) { len = 256u; }
    const volatile uint8_t *p = (const volatile uint8_t *)addr;

    for (uint32_t off = 0u; off < len; off += 16u) {
        uint32_t n = ((len - off) > 16u) ? 16u : (len - off);
        board_console_write("  0x");
        put_hex32(addr + off);
        board_console_write(": ");
        for (uint32_t i = 0u; i < 16u; ++i) {
            if (i < n) { put_hex8(p[off + i]); put_ch(' '); }
            else       { board_console_write("   "); }
        }
        board_console_write(" |");
        for (uint32_t i = 0u; i < n; ++i) {
            uint8_t b = p[off + i];
            put_ch((b >= 0x20u && b <= 0x7Eu) ? (char)b : '.');
        }
        board_console_write("|\r\n");
    }
}

static void run_full_sweep(uint32_t mb_to_test)
{
    if (!check_mddr_ready()) {
        return;
    }
    uint32_t max_mb = (s_detected_bytes > 0u) ? (s_detected_bytes / (1024u * 1024u)) : 64u;
    if (mb_to_test == 0u || mb_to_test > max_mb) {
        mb_to_test = max_mb;
    }

    uint32_t bytes = mb_to_test * 1024u * 1024u;
    board_console_write("  Running 3-pass LFSR + Inverse March across ");
    put_u32(mb_to_test);
    board_console_write(" MB (0xA0000000 .. 0x");
    put_hex32(DDR2_BASE_ADDR + bytes - 1u);
    board_console_write(") ");

    uint32_t t0 = s_ms_ticks;
    bool ok = test_lfsr_march_region(DDR2_BASE_ADDR, bytes, true);
    uint32_t dt = s_ms_ticks - t0;

    board_led_set(0u, ok);
    board_led_set(1u, !ok);

    if (ok) {
        board_console_write(" PASS! (");
        put_u32(dt);
        board_console_write(" ms)\r\n");
    }
}

static void dispatch_cmd(char *line)
{
    char *cmd = strtok(line, " \t");
    if (cmd == NULL) {
        return;
    }

    if (strcmp(cmd, "help") == 0) {
        board_console_write(
            "Commands:\r\n"
            "  status                  Dump MDDR DDRC, PHY DLL & Cache status registers\r\n"
            "  quick                   Re-run fast 1 MB boot test suite + HPDMA + benchmark\r\n"
            "  full [mb]               Run 3-pass LFSR + Inverse March across all 64 MB (or [mb])\r\n"
            "  dma [hex_addr]          Run 4 KB eSRAM <-> DDR2 MSS_HPDMA verification\r\n"
            "  bench [mb]              Measure CPU vs. HPDMA DDR2 throughput (default 4 MB)\r\n"
            "  read <hex_addr> [len]   Hex+ASCII dump from DDR2 (e.g. 'read A0000000 64')\r\n"
            "  write <hex_addr> <hex>  Write 32-bit hex word to DDR2 (e.g. 'write A0000000 CAFEBABE')\r\n");
    } else if (strcmp(cmd, "status") == 0) {
        (void)check_mddr_ready();
    } else if (strcmp(cmd, "quick") == 0) {
        (void)ddr_test_run_boot_suite();
    } else if (strcmp(cmd, "full") == 0) {
        char *m_tok = strtok(NULL, " \t");
        uint32_t mb = (m_tok != NULL) ? (uint32_t)strtoul(m_tok, NULL, 0) : 64u;
        run_full_sweep(mb);
    } else if (strcmp(cmd, "dma") == 0) {
        char *a_tok = strtok(NULL, " \t");
        uint32_t addr = (a_tok != NULL) ? (uint32_t)strtoul(a_tok, NULL, 16) : DDR2_BASE_ADDR;
        if (check_mddr_ready()) {
            (void)test_hpdma_burst(addr & ~3u);
        }
    } else if (strcmp(cmd, "bench") == 0) {
        char *m_tok = strtok(NULL, " \t");
        uint32_t mb = (m_tok != NULL) ? (uint32_t)strtoul(m_tok, NULL, 0) : 4u;
        if (mb == 0u) { mb = 4u; }
        if (mb > 64u) { mb = 64u; }
        if (check_mddr_ready()) {
            run_bandwidth_benchmark(DDR2_BASE_ADDR, mb * 1024u * 1024u);
        }
    } else if (strcmp(cmd, "read") == 0) {
        char *a_tok = strtok(NULL, " \t");
        char *l_tok = strtok(NULL, " \t");
        uint32_t addr = (a_tok != NULL) ? (uint32_t)strtoul(a_tok, NULL, 16) : DDR2_BASE_ADDR;
        uint32_t len  = (l_tok != NULL) ? (uint32_t)strtoul(l_tok, NULL, 0)  : 64u;
        if (len == 0u) { len = 64u; }
        if (check_mddr_ready()) {
            hexdump_ddr(addr, len);
        }
    } else if (strcmp(cmd, "write") == 0) {
        char *a_tok = strtok(NULL, " \t");
        char *v_tok = strtok(NULL, " \t");
        if (a_tok == NULL || v_tok == NULL) {
            board_console_write("  Usage: write <hex_addr> <hex_val32>\r\n");
            return;
        }
        if (check_mddr_ready()) {
            uint32_t addr = (uint32_t)strtoul(a_tok, NULL, 16) & ~3u;
            uint32_t val  = (uint32_t)strtoul(v_tok, NULL, 16);
            *(volatile uint32_t *)addr = val;
            __DSB();
            board_console_write("  [0x");
            put_hex32(addr);
            board_console_write("] <= 0x");
            put_hex32(val);
            board_console_write(" (readback: 0x");
            put_hex32(*(volatile uint32_t *)addr);
            board_console_write(")\r\n");
        }
    } else {
        board_console_write("  Unknown command. Type 'help'.\r\n");
    }
}

void ddr_test_console_poll(void)
{
    /* Physical SW2 button shortcut triggers full 64 MB sweep */
    if (board_button_pressed(0u)) {
        uint32_t t0 = s_ms_ticks;
        while ((s_ms_ticks - t0) < 35u) { ; }
        if (board_button_pressed(0u)) {
            while (board_button_pressed(0u)) { ; }
            board_console_write("\r\n[SW2] Starting full 64 MB DDR2 stress sweep...\r\n");
            run_full_sweep(64u);
            board_console_write("ddr> ");
            return;
        }
    }

    uint8_t c = 0u;
    if (MSS_UART_get_rx(board_console_uart(), &c, 1u) == 0u) {
        return;
    }

    if (c == '\r' || c == '\n') {
        board_console_write("\r\n");
        s_cmd_buf[s_cmd_len] = '\0';
        /* Note: 'quick' already prints its own prompt */
        bool was_quick = (strcmp(s_cmd_buf, "quick") == 0);
        dispatch_cmd(s_cmd_buf);
        s_cmd_len = 0u;
        if (!was_quick) {
            board_console_write("ddr> ");
        }
    } else if ((c == 0x08u || c == 0x7Fu) && s_cmd_len > 0u) {
        s_cmd_len--;
        board_console_write("\b \b");
    } else if (c >= ' ' && c <= '~' && s_cmd_len < (sizeof(s_cmd_buf) - 1u)) {
        s_cmd_buf[s_cmd_len++] = (char)c;
        MSS_UART_polled_tx(board_console_uart(), &c, 1u);
    }
}
