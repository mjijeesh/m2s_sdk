/**
 * @file sst26.h
 * @brief Modular SST26VF064B / SST26 SPI NOR Flash Controller Driver (`dev::sst26`).
 */
#ifndef SDK_DEV_SST26_H
#define SDK_DEV_SST26_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "mss_spi.h"

#define SST26_PAGE_SIZE         256u
#define SST26_SECTOR_SIZE_4K    4096u

typedef struct {
    uint8_t     manufacturer_id;
    uint8_t     device_type;
    uint8_t     device_id;
    uint32_t    capacity_bytes;
    const char *part_number;
} sst26_info_t;

typedef struct {
    mss_spi_instance_t *spi;
    mss_spi_slave_t     slave;
    sst26_info_t        info;
} sst26_dev_t;

bool    sst26_init(sst26_dev_t *dev, mss_spi_instance_t *spi, mss_spi_slave_t ss, uint32_t clk_div);
void    sst26_read_jedec_id(sst26_dev_t *dev, sst26_info_t *out_info);
uint8_t sst26_read_status(const sst26_dev_t *dev);
uint8_t sst26_read_config(const sst26_dev_t *dev);

void    sst26_global_unlock(const sst26_dev_t *dev);
void    sst26_read_bpr(const sst26_dev_t *dev, uint8_t bpr_out[18]);

void    sst26_read(const sst26_dev_t *dev, uint32_t addr, uint8_t *dst, uint32_t len);
bool    sst26_erase_sector_4k(const sst26_dev_t *dev, uint32_t addr);
bool    sst26_erase_chip(const sst26_dev_t *dev);
bool    sst26_write(const sst26_dev_t *dev, uint32_t addr, const uint8_t *src, uint32_t len);

#endif /* SDK_DEV_SST26_H */
