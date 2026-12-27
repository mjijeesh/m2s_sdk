/**
 * @file ymodem.h
 * @brief Modular YMODEM / YMODEM-1K (CRC-16-CCITT) Receiver Module (`dev::ymodem`).
 *
 * Transport- and storage-agnostic YMODEM receiver compatible with Tera Term,
 * ExtraPuTTY, Minicom (`sb` / `lrzsz`), and Python `ymodem` senders:
 *   - Supports both 128-byte (`SOH 0x01`) and 1024-byte (`STX 0x02`) packets
 *   - Parses Block 0 filename and exact decimal file length (truncating trailing 0x1A padding)
 *   - Handles duplicate block re-ACK, corrupt block NAK/retry, double-CAN abort,
 *     single-EOT & double-EOT senders, and optional empty-filename end-of-batch Block 0
 */
#ifndef SDK_DEV_YMODEM_H
#define SDK_DEV_YMODEM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define YMODEM_FILE_NAME_MAX    64u

typedef enum {
    YMODEM_OK = 0,
    YMODEM_ERR_TIMEOUT,
    YMODEM_ERR_ABORTED,
    YMODEM_ERR_RETRIES,
    YMODEM_ERR_HEADER,
    YMODEM_ERR_STORAGE,
    YMODEM_ERR_PARAM
} ymodem_status_t;

typedef struct {
    /* Transport callbacks (e.g. MMUART0 with millisecond timeout) */
    bool (*rx_byte)(uint8_t *out_ch, uint32_t timeout_ms, void *ctx);
    void (*tx_byte)(uint8_t ch, void *ctx);

    /* Storage callbacks (e.g. SST26 SPI flash sector erase + page write) */
    bool (*on_begin)(const char *filename, uint32_t file_size, void *ctx);
    bool (*on_data)(uint32_t offset, const uint8_t *data, uint32_t len, void *ctx);
    bool (*on_end)(uint32_t total_bytes, uint16_t crc16_file, void *ctx);

    void *user_ctx;
} ymodem_io_t;

typedef struct {
    char     filename[YMODEM_FILE_NAME_MAX];
    uint32_t declared_size;
    uint32_t received_bytes;
    uint32_t packets_ok;
    uint32_t retries;
    uint16_t file_crc16;
} ymodem_result_t;

uint16_t        ymodem_crc16_ccitt(uint16_t seed, const uint8_t *data, uint32_t len);
ymodem_status_t ymodem_receive(const ymodem_io_t *io, ymodem_result_t *result);
const char     *ymodem_status_str(ymodem_status_t st);

#endif /* SDK_DEV_YMODEM_H */
