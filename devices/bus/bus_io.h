#ifndef SDK_DEV_BUS_IO_H
#define SDK_DEV_BUS_IO_H

#include <stdint.h>
#include "mss_spi.h"

void bus_delay_us(uint32_t us);
void bus_delay_ms(uint32_t ms);

void bus_spi_write_bytes(mss_spi_instance_t *spi, const uint8_t *tx, uint32_t len);
void bus_spi_read_bytes(mss_spi_instance_t *spi, uint8_t *rx, uint32_t len);
void bus_spi_repeat_be16(mss_spi_instance_t *spi, uint16_t word, uint32_t count);

void bus_i2c0_init(void);
int  bus_i2c0_transfer(uint8_t addr_7bit,
                       const uint8_t *tx, uint32_t tx_len,
                       uint8_t *rx, uint32_t rx_len);

#endif /* SDK_DEV_BUS_IO_H */
