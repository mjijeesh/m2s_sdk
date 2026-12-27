/**
 * @file ddr_test.h
 * @brief Comprehensive 64 MB External DDR2 (MDDR @ 0xA0000000) Diagnostics,
 *        HPDMA Burst Verification, Bandwidth Benchmark & Interactive UART Shell.
 */
#ifndef DDR_TEST_H
#define DDR_TEST_H

#include <stdbool.h>
#include <stdint.h>

#define DDR2_BASE_ADDR          0xA0000000u
#define DDR2_MAX_SIZE_BYTES     (64u * 1024u * 1024u)   /* 64 MB (Alliance AS4C32M16SB) */
#define DDR2_QUICK_SIZE_BYTES   (1u  * 1024u * 1024u)   /* 1 MB boot sweep */
#define DDR2_BENCH_SIZE_BYTES   (4u  * 1024u * 1024u)   /* 4 MB throughput benchmark */

void ddr_test_tick_1ms(void);
bool ddr_test_run_boot_suite(void);
void ddr_test_console_poll(void);

#endif /* DDR_TEST_H */
