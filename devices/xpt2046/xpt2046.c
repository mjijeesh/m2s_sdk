#include "xpt2046.h"
#include "bus_io.h"
#include "board_pins.h"
#include "m2sxxx.h"
#include <stdlib.h>

void xpt2046_init(void)
{
    MSS_GPIO_config(ARDUINO_TP_CS_PIN,  MSS_GPIO_OUTPUT_MODE);
    MSS_GPIO_config(ARDUINO_TP_IRQ_PIN, MSS_GPIO_INPUT_MODE);
    MSS_GPIO_set_output(ARDUINO_TP_CS_PIN, 1u);
}

static uint16_t sample_xpt(uint8_t cmd)
{
    SPI_TypeDef *hw = ARDUINO_SPI->hw_reg;
    uint32_t old_ctrl = hw->CONTROL;
    uint32_t old_clk  = hw->CLK_GEN;
    uint8_t  rx[3]    = {0u, 0u, 0u};

    hw->CONTROL &= ~1u;
    hw->CLK_GEN  = 31u;
    hw->TXRXDF_SIZE = 8u;
    hw->COMMAND |= 0x0Cu;
    hw->CONTROL  = (hw->CONTROL & ~0x00FFFF00u) | (3u << 8);
    hw->CONTROL |= 1u;

    MSS_GPIO_set_output(ARDUINO_TP_CS_PIN, 0u);
    bus_delay_us(2u);
    hw->TX_DATA = cmd;
    hw->TX_DATA = 0u;
    hw->TX_DATA = 0u;

    while ((hw->STATUS & 1u) == 0u) { ; }
    for (uint8_t i = 0u; i < 3u; ++i) {
        while ((hw->STATUS & (1u << 6)) != 0u) { ; }
        rx[i] = (uint8_t)hw->RX_DATA;
    }
    MSS_GPIO_set_output(ARDUINO_TP_CS_PIN, 1u);

    hw->CONTROL &= ~1u;
    hw->CLK_GEN  = old_clk;
    hw->COMMAND |= 0x0Cu;
    hw->CONTROL  = old_ctrl;

    return (uint16_t)(((((uint16_t)rx[1] << 8) | rx[2]) >> 4) & 0x07FFu);
}

bool xpt2046_read(gfx_touch_t *out)
{
    if (out == 0) {
        return false;
    }
    if ((MSS_GPIO_get_inputs() & ARDUINO_TP_IRQ_MASK) != 0u) {
        out->pressed = false;
        return false;
    }

    uint16_t x0 = sample_xpt(0xD0u), y0 = sample_xpt(0x90u);
    uint16_t x1 = sample_xpt(0xD0u), y1 = sample_xpt(0x90u);
    if (abs((int)x0 - (int)x1) > 45 || abs((int)y0 - (int)y1) > 45) {
        return false;
    }

    int32_t rx = (x0 + x1) / 2;
    int32_t ry = (y0 + y1) / 2;

    int32_t px = (rx * 128) / 1000 - 14;
    int32_t py = 348 - (ry * 175) / 1000;
    if (px < 0) px = 0; else if (px > 239) px = 239;
    if (py < 0) py = 0; else if (py > 319) py = 319;

    out->x       = (uint16_t)px;
    out->y       = (uint16_t)py;
    out->pressed = true;
    return true;
}
