#include "sst26.h"
#include "bus_io.h"
#include <string.h>

#define SST26_CMD_PAGE_PROG     0x02u
#define SST26_CMD_READ          0x03u
#define SST26_CMD_RDSR          0x05u
#define SST26_CMD_WREN          0x06u
#define SST26_CMD_SECTOR_ERASE  0x20u
#define SST26_CMD_RDCR          0x35u
#define SST26_CMD_RBPR          0x72u
#define SST26_CMD_ULBPR         0x98u
#define SST26_CMD_JEDEC_ID      0x9Fu
#define SST26_CMD_CHIP_ERASE    0xC7u
#define SST26_CMD_BLOCK_ERASE   0xD8u

#define SST26_SR_WIP_MASK       0x01u

static void send_simple_cmd(const sst26_dev_t *dev, uint8_t opcode)
{
    MSS_SPI_set_slave_select(dev->spi, dev->slave);
    MSS_SPI_transfer_block(dev->spi, &opcode, 1u, NULL, 0u);
    MSS_SPI_clear_slave_select(dev->spi, dev->slave);
}

static bool wait_not_busy(const sst26_dev_t *dev, uint32_t timeout_ms)
{
    uint32_t elapsed_us = 0u;
    while ((sst26_read_status(dev) & SST26_SR_WIP_MASK) != 0u) {
        bus_delay_us(50u);
        elapsed_us += 50u;
        if ((elapsed_us / 1000u) > timeout_ms) {
            return false;
        }
    }
    return true;
}

static void decode_sst26_part(sst26_info_t *info)
{
    info->part_number    = "Unknown-SPI-NOR";
    info->capacity_bytes = 0u;

    if (info->manufacturer_id == 0xBFu && info->device_type == 0x26u) {
        switch (info->device_id) {
            case 0x41u:
                info->part_number    = "SST26VF016B (2 MB)";
                info->capacity_bytes = 2u * 1024u * 1024u;
                break;
            case 0x42u:
                info->part_number    = "SST26VF032B (4 MB)";
                info->capacity_bytes = 4u * 1024u * 1024u;
                break;
            case 0x43u:
                info->part_number    = "SST26VF064B (8 MB)";
                info->capacity_bytes = 8u * 1024u * 1024u;
                break;
            default:
                info->part_number    = "SST26VFxxx";
                break;
        }
    } else if (info->manufacturer_id != 0x00u && info->manufacturer_id != 0xFFu) {
        info->part_number = "JEDEC-SPI-NOR";
        if (info->device_id >= 0x14u && info->device_id <= 0x19u) {
            info->capacity_bytes = (1u << info->device_id);
        }
    }
}

uint8_t sst26_read_status(const sst26_dev_t *dev)
{
    uint8_t cmd = SST26_CMD_RDSR;
    uint8_t sr  = 0u;

    MSS_SPI_set_slave_select(dev->spi, dev->slave);
    MSS_SPI_transfer_block(dev->spi, &cmd, 1u, &sr, 1u);
    MSS_SPI_clear_slave_select(dev->spi, dev->slave);
    return sr;
}

uint8_t sst26_read_config(const sst26_dev_t *dev)
{
    uint8_t cmd = SST26_CMD_RDCR;
    uint8_t cr  = 0u;

    MSS_SPI_set_slave_select(dev->spi, dev->slave);
    MSS_SPI_transfer_block(dev->spi, &cmd, 1u, &cr, 1u);
    MSS_SPI_clear_slave_select(dev->spi, dev->slave);
    return cr;
}

void sst26_read_jedec_id(sst26_dev_t *dev, sst26_info_t *out_info)
{
    uint8_t cmd   = SST26_CMD_JEDEC_ID;
    uint8_t id[3] = { 0u, 0u, 0u };

    MSS_SPI_set_slave_select(dev->spi, dev->slave);
    MSS_SPI_transfer_block(dev->spi, &cmd, 1u, id, 3u);
    MSS_SPI_clear_slave_select(dev->spi, dev->slave);

    dev->info.manufacturer_id = id[0];
    dev->info.device_type     = id[1];
    dev->info.device_id       = id[2];
    decode_sst26_part(&dev->info);

    if (out_info != NULL) {
        *out_info = dev->info;
    }
}

void sst26_global_unlock(const sst26_dev_t *dev)
{
    send_simple_cmd(dev, SST26_CMD_WREN);
    send_simple_cmd(dev, SST26_CMD_ULBPR);
    (void)wait_not_busy(dev, 50u);
}

void sst26_read_bpr(const sst26_dev_t *dev, uint8_t bpr_out[18])
{
    uint8_t cmd = SST26_CMD_RBPR;

    MSS_SPI_set_slave_select(dev->spi, dev->slave);
    MSS_SPI_transfer_block(dev->spi, &cmd, 1u, bpr_out, 18u);
    MSS_SPI_clear_slave_select(dev->spi, dev->slave);
}

bool sst26_init(sst26_dev_t *dev, mss_spi_instance_t *spi, mss_spi_slave_t ss, uint32_t clk_div)
{
    if (dev == NULL || spi == NULL) {
        return false;
    }

    dev->spi   = spi;
    dev->slave = ss;
    memset(&dev->info, 0, sizeof(dev->info));

    MSS_SPI_init(spi);
    MSS_SPI_configure_master_mode(spi, ss, MSS_SPI_MODE0, clk_div, 8u);

    sst26_read_jedec_id(dev, NULL);
    if (dev->info.manufacturer_id == 0x00u || dev->info.manufacturer_id == 0xFFu) {
        return false;
    }

    sst26_global_unlock(dev);
    return true;
}

void sst26_read(const sst26_dev_t *dev, uint32_t addr, uint8_t *dst, uint32_t len)
{
    uint32_t done = 0u;

    if (dev == NULL || dst == NULL || len == 0u) {
        return;
    }

    while (done < len) {
        uint32_t cur   = addr + done;
        uint32_t chunk = ((len - done) > 32768u) ? 32768u : (len - done);
        uint8_t  tx[4] = {
            SST26_CMD_READ,
            (uint8_t)((cur >> 16) & 0xFFu),
            (uint8_t)((cur >> 8)  & 0xFFu),
            (uint8_t)(cur         & 0xFFu)
        };

        MSS_SPI_set_slave_select(dev->spi, dev->slave);
        MSS_SPI_transfer_block(dev->spi, tx, 4u, &dst[done], (uint16_t)chunk);
        MSS_SPI_clear_slave_select(dev->spi, dev->slave);

        done += chunk;
    }
}

bool sst26_erase_sector_4k(const sst26_dev_t *dev, uint32_t addr)
{
    if (dev == NULL) {
        return false;
    }

    uint8_t  opcode  = (dev->info.manufacturer_id == 0xBFu && addr < 0x10000u)
                       ? SST26_CMD_BLOCK_ERASE : SST26_CMD_SECTOR_ERASE;
    uint32_t aligned = (opcode == SST26_CMD_BLOCK_ERASE) ? (addr & ~0xFFFFu) : (addr & ~0xFFFu);
    uint8_t  tx[4]   = {
        opcode,
        (uint8_t)((aligned >> 16) & 0xFFu),
        (uint8_t)((aligned >> 8)  & 0xFFu),
        (uint8_t)(aligned         & 0xFFu)
    };

    send_simple_cmd(dev, SST26_CMD_WREN);

    MSS_SPI_set_slave_select(dev->spi, dev->slave);
    MSS_SPI_transfer_block(dev->spi, tx, 4u, NULL, 0u);
    MSS_SPI_clear_slave_select(dev->spi, dev->slave);

    return wait_not_busy(dev, 200u);
}

bool sst26_erase_chip(const sst26_dev_t *dev)
{
    if (dev == NULL) {
        return false;
    }

    send_simple_cmd(dev, SST26_CMD_WREN);
    send_simple_cmd(dev, SST26_CMD_CHIP_ERASE);
    return wait_not_busy(dev, 1000u);
}

bool sst26_write(const sst26_dev_t *dev, uint32_t addr, const uint8_t *src, uint32_t len)
{
    uint32_t idx = 0u;
    uint32_t cur = addr;

    if (dev == NULL || src == NULL) {
        return false;
    }

    while (idx < len) {
        uint32_t rem   = SST26_PAGE_SIZE - (cur & (SST26_PAGE_SIZE - 1u));
        uint32_t chunk = ((len - idx) < rem) ? (len - idx) : rem;
        uint8_t  tx[4u + SST26_PAGE_SIZE];

        tx[0] = SST26_CMD_PAGE_PROG;
        tx[1] = (uint8_t)((cur >> 16) & 0xFFu);
        tx[2] = (uint8_t)((cur >> 8)  & 0xFFu);
        tx[3] = (uint8_t)(cur         & 0xFFu);
        memcpy(&tx[4], &src[idx], chunk);

        send_simple_cmd(dev, SST26_CMD_WREN);

        MSS_SPI_set_slave_select(dev->spi, dev->slave);
        MSS_SPI_transfer_block(dev->spi, tx, (uint16_t)(4u + chunk), NULL, 0u);
        MSS_SPI_clear_slave_select(dev->spi, dev->slave);

        if (!wait_not_busy(dev, 50u)) {
            return false;
        }

        cur += chunk;
        idx += chunk;
    }
    return true;
}
