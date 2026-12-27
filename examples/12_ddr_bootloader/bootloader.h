/**
 * @file bootloader.h
 * @brief SmartFusion2 eNVM Bootloader: UART0 YMODEM / SST26 Flash -> 64 MB DDR2.
 */
#ifndef DDR_BOOTLOADER_H
#define DDR_BOOTLOADER_H

#include <stdbool.h>
#include <stdint.h>
#include "sst26.h"

#define BL_DDR_LOAD_ADDR        0xA0000000u
#define BL_DDR_CODE_MAX_BYTES   (32u * 1024u * 1024u)   /* 32 MB code region */

/* Persistent app slot in 8 MB SST26 SPI0 flash (offset 1 MB -> up to 7 MB app!) */
#define BL_FLASH_SLOT_HDR_ADDR  0x00100000u
#define BL_FLASH_SLOT_DATA_ADDR 0x00101000u
#define BL_FLASH_SLOT_MAX_BYTES (7u * 1024u * 1024u - 0x1000u)
#define BL_IMAGE_MAGIC          0x31424453u             /* 'SDB1' */

typedef struct {
    uint32_t magic;
    uint32_t size_bytes;
    uint16_t crc16;
    uint16_t reserved;
    char     filename[52];
} bl_image_hdr_t;

void bootloader_tick_1ms(void);
void bootloader_init(sst26_dev_t *flash);
void bootloader_poll(void);

#endif /* DDR_BOOTLOADER_H */