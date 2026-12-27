#include "bus_io.h"
#include "m2sxxx.h"
#include "system_m2sxxx.h"
#include "mss_timer.h"

#define SPI_CTRL_EN         (1u << 0)
#define SPI_COUNT_MASK      0x00FFFF00u
#define SPI_COUNT_SHIFT     8u
#define SPI_STAT_DONE       (1u << 0)
#define SPI_STAT_RX_EMPTY   (1u << 6)
#define SPI_STAT_TX_FULL    (1u << 8)
#define SPI_CMD_FIFO_CLR    0x0000000Cu

#define I2C_AA              (1u << 2)
#define I2C_SI              (1u << 3)
#define I2C_STO             (1u << 4)
#define I2C_STA             (1u << 5)
#define I2C_ENS1            (1u << 6)
#define I2C_CR2             (1u << 7)
#define I2C_CFG_100K        (I2C_ENS1 | I2C_CR2)

static uint32_t apb0_hz(void)
{
    return (g_FrequencyPCLK0 != 0u) ? g_FrequencyPCLK0 : SystemCoreClock;
}

void bus_delay_us(uint32_t us)
{
    if (us == 0u) {
        return;
    }
    uint32_t t_us = apb0_hz() / 1000000u;
    if (t_us == 0u) {
        t_us = 1u;
    }
    MSS_TIM2_init(MSS_TIMER_ONE_SHOT_MODE);
    MSS_TIM2_disable_irq();
    MSS_TIM2_load_immediate(us * t_us);
    MSS_TIM2_start();
    while (MSS_TIM2_get_current_value() > 0u) {
        ;
    }
    MSS_TIM2_stop();
}

void bus_delay_ms(uint32_t ms)
{
    uint32_t t_ms = apb0_hz() / 1000u;
    while (ms > 0u) {
        uint32_t slice = (ms > 500u) ? 500u : ms;
        MSS_TIM2_init(MSS_TIMER_ONE_SHOT_MODE);
        MSS_TIM2_disable_irq();
        MSS_TIM2_load_immediate(slice * t_ms);
        MSS_TIM2_start();
        while (MSS_TIM2_get_current_value() > 0u) {
            ;
        }
        MSS_TIM2_stop();
        ms -= slice;
    }
}

void bus_spi_write_bytes(mss_spi_instance_t *spi, const uint8_t *tx, uint32_t len)
{
    if (spi == 0 || tx == 0 || len == 0u) {
        return;
    }
    SPI_TypeDef *hw = spi->hw_reg;

    while (len > 0u) {
        uint32_t n = (len > 0xFFF0u) ? 0xFFF0u : len;
        len -= n;

        hw->COMMAND |= SPI_CMD_FIFO_CLR;
        hw->CONTROL &= ~SPI_CTRL_EN;
        hw->CONTROL  = (hw->CONTROL & ~SPI_COUNT_MASK) | (n << SPI_COUNT_SHIFT);
        hw->TXRXDF_SIZE = 8u;
        hw->CONTROL |= SPI_CTRL_EN;

        for (uint32_t i = 0u; i < n; ++i) {
            while ((hw->STATUS & SPI_STAT_TX_FULL) != 0u) {
                if ((hw->STATUS & SPI_STAT_RX_EMPTY) == 0u) {
                    (void)hw->RX_DATA;
                }
            }
            hw->TX_DATA = tx[i];
        }
        while ((hw->STATUS & SPI_STAT_DONE) == 0u) {
            ;
        }
        hw->COMMAND |= SPI_CMD_FIFO_CLR;
    }
}

void bus_spi_read_bytes(mss_spi_instance_t *spi, uint8_t *rx, uint32_t len)
{
    if (spi == 0 || rx == 0 || len == 0u) {
        return;
    }
    SPI_TypeDef *hw = spi->hw_reg;

    while (len > 0u) {
        uint32_t n = (len > 32u) ? 32u : len;
        len -= n;

        hw->COMMAND |= SPI_CMD_FIFO_CLR;
        hw->CONTROL &= ~SPI_CTRL_EN;
        hw->CONTROL  = (hw->CONTROL & ~SPI_COUNT_MASK) | (n << SPI_COUNT_SHIFT);
        hw->TXRXDF_SIZE = 8u;
        hw->CONTROL |= SPI_CTRL_EN;

        for (uint32_t i = 0u; i < n; ++i) {
            hw->TX_DATA = 0xFFu;
        }
        while ((hw->STATUS & SPI_STAT_DONE) == 0u) {
            ;
        }
        for (uint32_t i = 0u; i < n; ++i) {
            while ((hw->STATUS & SPI_STAT_RX_EMPTY) != 0u) {
                ;
            }
            *rx++ = (uint8_t)hw->RX_DATA;
        }
    }
}

void bus_spi_repeat_be16(mss_spi_instance_t *spi, uint16_t word, uint32_t count)
{
    uint8_t buf[256];
    uint8_t hi = (uint8_t)(word >> 8);
    uint8_t lo = (uint8_t)(word & 0xFFu);

    for (uint32_t i = 0u; i < 128u; ++i) {
        buf[2u * i]      = hi;
        buf[2u * i + 1u] = lo;
    }
    while (count > 0u) {
        uint32_t n = (count > 128u) ? 128u : count;
        bus_spi_write_bytes(spi, buf, n * 2u);
        count -= n;
    }
}

static int i2c0_wait_si(void)
{
    volatile uint32_t guard = 300000u;
    while (((I2C0->CTRL & I2C_SI) == 0u) && (guard > 0u)) {
        guard--;
    }
    return (guard > 0u) ? 0 : -1;
}

void bus_i2c0_init(void)
{
    SYSREG->SOFT_RST_CR |= SYSREG_I2C0_SOFTRESET_MASK;
    for (volatile uint32_t i = 0u; i < 400u; ++i) { __NOP(); }
    SYSREG->SOFT_RST_CR &= ~SYSREG_I2C0_SOFTRESET_MASK;
    for (volatile uint32_t i = 0u; i < 400u; ++i) { __NOP(); }
    I2C0->CTRL = I2C_CFG_100K;
}

static void i2c0_send_stop(void)
{
    I2C0->CTRL = (uint8_t)(I2C_CFG_100K | I2C_STO);
    volatile uint32_t guard = 50000u;
    while (((I2C0->CTRL & I2C_STO) != 0u) && (guard > 0u)) {
        guard--;
    }
    for (volatile uint32_t i = 0u; i < 800u; ++i) { __NOP(); }
}

int bus_i2c0_transfer(uint8_t addr_7bit,
                      const uint8_t *tx, uint32_t tx_len,
                      uint8_t *rx, uint32_t rx_len)
{
    if (tx != 0 && tx_len > 0u) {
        I2C0->CTRL = (uint8_t)(I2C_CFG_100K | I2C_STA);
        if (i2c0_wait_si() != 0) { bus_i2c0_init(); return -1; }
        if (I2C0->STATUS != 0x08u && I2C0->STATUS != 0x10u) { i2c0_send_stop(); return -2; }

        I2C0->DATA = (uint8_t)(addr_7bit << 1);
        I2C0->CTRL = I2C_CFG_100K;
        if (i2c0_wait_si() != 0) { bus_i2c0_init(); return -3; }
        if (I2C0->STATUS != 0x18u) { i2c0_send_stop(); return -4; }

        for (uint32_t i = 0u; i < tx_len; ++i) {
            I2C0->DATA = tx[i];
            I2C0->CTRL = I2C_CFG_100K;
            if (i2c0_wait_si() != 0) { bus_i2c0_init(); return -5; }
            if (I2C0->STATUS != 0x28u) { i2c0_send_stop(); return -6; }
        }
        i2c0_send_stop();
    }

    if (rx != 0 && rx_len > 0u) {
        I2C0->CTRL = (uint8_t)(I2C_CFG_100K | I2C_STA);
        if (i2c0_wait_si() != 0) { bus_i2c0_init(); return -7; }
        if (I2C0->STATUS != 0x08u && I2C0->STATUS != 0x10u) { i2c0_send_stop(); return -8; }

        I2C0->DATA = (uint8_t)((addr_7bit << 1) | 1u);
        I2C0->CTRL = I2C_CFG_100K;
        if (i2c0_wait_si() != 0) { bus_i2c0_init(); return -9; }
        if (I2C0->STATUS != 0x40u) { i2c0_send_stop(); return -10; }

        for (uint32_t i = 0u; i < rx_len; ++i) {
            I2C0->CTRL = ((i + 1u) < rx_len) ? (uint8_t)(I2C_CFG_100K | I2C_AA) : I2C_CFG_100K;
            if (i2c0_wait_si() != 0) { bus_i2c0_init(); return -11; }
            if (I2C0->STATUS != 0x50u && I2C0->STATUS != 0x58u) { i2c0_send_stop(); return -12; }
            rx[i] = I2C0->DATA;
        }
        i2c0_send_stop();
    }
    return 0;
}
