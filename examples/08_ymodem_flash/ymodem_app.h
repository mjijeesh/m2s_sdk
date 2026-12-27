/**
 * @file ymodem_app.h
 * @brief Interactive YMODEM -> SST26 SPI0 Flash Loader & Verifier Application.
 *
 * Commands over MMUART0 (115200 8N1):
 *   - help                  : Show command reference
 *   - info                  : Show SST26 JEDEC ID & last stored file metadata
 *   - rx [hex_addr]         : Receive file via YMODEM (128B/1K CRC-16) into SST26
 *                             (default destination: 0x010000; auto-erases 4KB/64KB blocks
 *                             on the fly and verifies full-file CRC-16 from flash!)
 *   - read <hex_addr> [len] : Hex + ASCII dump from SST26 flash
 *   - verify                : Re-read last uploaded file from SST26 & check CRC-16
 */
#ifndef YMODEM_APP_H
#define YMODEM_APP_H

#include <stdint.h>
#include "sst26.h"

void ymodem_app_init(sst26_dev_t *flash);
void ymodem_app_tick_1ms(void);
void ymodem_app_poll(void);

#endif /* YMODEM_APP_H */
