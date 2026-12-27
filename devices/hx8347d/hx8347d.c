#include "hx8347d.h"
#include "bus_io.h"
#include "board_pins.h"

static void hx_byte(uint8_t b, uint8_t is_data)
{
    MSS_GPIO_set_output(ARDUINO_LCD_DC_PIN, is_data);
    MSS_GPIO_set_output(ARDUINO_LCD_CS_PIN, 0u);
    bus_spi_write_bytes(ARDUINO_SPI, &b, 1u);
    MSS_GPIO_set_output(ARDUINO_LCD_CS_PIN, 1u);
}

static void hx_reg(uint8_t reg, uint8_t val)
{
    hx_byte(reg, 0u);
    hx_byte(val, 1u);
}

static void hx_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    hx_reg(0x02u, (uint8_t)(x0 >> 8)); hx_reg(0x03u, (uint8_t)x0);
    hx_reg(0x04u, (uint8_t)(x1 >> 8)); hx_reg(0x05u, (uint8_t)x1);
    hx_reg(0x06u, (uint8_t)(y0 >> 8)); hx_reg(0x07u, (uint8_t)y0);
    hx_reg(0x08u, (uint8_t)(y1 >> 8)); hx_reg(0x09u, (uint8_t)y1);
    hx_byte(0x22u, 0u);
}

static void hx_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb565)
{
    if (w == 0u || h == 0u) {
        return;
    }
    hx_window(x, y, (uint16_t)(x + w - 1u), (uint16_t)(y + h - 1u));
    MSS_GPIO_set_output(ARDUINO_LCD_DC_PIN, 1u);
    MSS_GPIO_set_output(ARDUINO_LCD_CS_PIN, 0u);
    bus_spi_repeat_be16(ARDUINO_SPI, rgb565, (uint32_t)w * (uint32_t)h);
    MSS_GPIO_set_output(ARDUINO_LCD_CS_PIN, 1u);
}

static void hx_draw_bitmap(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *rgb565)
{
    if (w == 0u || h == 0u || rgb565 == 0) {
        return;
    }
    hx_window(x, y, (uint16_t)(x + w - 1u), (uint16_t)(y + h - 1u));

    uint8_t  buf[256];
    uint32_t total = (uint32_t)w * (uint32_t)h;
    uint32_t pos   = 0u;

    MSS_GPIO_set_output(ARDUINO_LCD_DC_PIN, 1u);
    MSS_GPIO_set_output(ARDUINO_LCD_CS_PIN, 0u);
    while (pos < total) {
        uint32_t n = ((total - pos) > 128u) ? 128u : (total - pos);
        for (uint32_t i = 0u; i < n; ++i) {
            uint16_t c = rgb565[pos + i];
            buf[2u * i]      = (uint8_t)(c >> 8);
            buf[2u * i + 1u] = (uint8_t)(c & 0xFFu);
        }
        bus_spi_write_bytes(ARDUINO_SPI, buf, n * 2u);
        pos += n;
    }
    MSS_GPIO_set_output(ARDUINO_LCD_CS_PIN, 1u);
}

static const gfx_display_t s_hx_disp = {
    .width       = 240u,
    .height      = 320u,
    .title       = "HX8347D Display (240x320)",
    .fill_rect   = hx_fill_rect,
    .draw_bitmap = hx_draw_bitmap
};

const gfx_display_t *hx8347d_init(void)
{
    MSS_GPIO_config(ARDUINO_SD_CS_PIN,  MSS_GPIO_OUTPUT_MODE);
    MSS_GPIO_config(ARDUINO_TP_CS_PIN,  MSS_GPIO_OUTPUT_MODE);
    MSS_GPIO_config(ARDUINO_LCD_CS_PIN, MSS_GPIO_OUTPUT_MODE);
    MSS_GPIO_config(ARDUINO_LCD_DC_PIN, MSS_GPIO_OUTPUT_MODE);
    MSS_GPIO_config(ARDUINO_LCD_BL_PIN, MSS_GPIO_OUTPUT_MODE);

    MSS_GPIO_set_output(ARDUINO_SD_CS_PIN,  1u);
    MSS_GPIO_set_output(ARDUINO_TP_CS_PIN,  1u);
    MSS_GPIO_set_output(ARDUINO_LCD_CS_PIN, 1u);
    MSS_GPIO_set_output(ARDUINO_LCD_BL_PIN, 1u);

    MSS_SPI_init(ARDUINO_SPI);
    MSS_SPI_configure_master_mode(ARDUINO_SPI, MSS_SPI_SLAVE_0, MSS_SPI_MODE3, 4u, 8u);
    MSS_SPI_set_slave_select(ARDUINO_SPI, MSS_SPI_SLAVE_0);

    static const uint8_t seq[][2] = {
        {0xEA,0x00}, {0xEB,0x20}, {0xEC,0x0C}, {0xED,0xC4},
        {0xE8,0x38}, {0xE9,0x10}, {0xF1,0x01}, {0xF2,0x10},
        {0x1B,0x1B}, {0x1A,0x01}, {0x24,0x2F}, {0x25,0x57}, {0x23,0x88},
        {0x18,0x34}, {0x19,0x01}, {0x01,0x00}, {0x1F,0x88}
    };
    for (uint32_t i = 0u; i < (sizeof(seq) / sizeof(seq[0])); ++i) {
        hx_reg(seq[i][0], seq[i][1]);
    }
    bus_delay_ms(5u); hx_reg(0x1Fu, 0x80u);
    bus_delay_ms(5u); hx_reg(0x1Fu, 0x90u);
    bus_delay_ms(5u); hx_reg(0x1Fu, 0xD0u);
    bus_delay_ms(5u);

    hx_reg(0x17u, 0x05u);
    hx_reg(0x36u, 0x00u);
    hx_reg(0x28u, 0x38u);
    bus_delay_ms(40u);
    hx_reg(0x28u, 0x3Fu);
    hx_reg(0x16u, 0x18u);

    return &s_hx_disp;
}
