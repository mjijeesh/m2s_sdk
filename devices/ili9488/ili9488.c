#include "ili9488.h"
#include "bus_io.h"
#include "board_pins.h"
#include "m2sxxx.h"

static void ili_cmd(uint8_t cmd)
{
    MSS_SPI_set_slave_select(MIKROBUS_SPI, MIKROBUS_SPI_SS);
    GPIO_BITBAND->GPIO_OUT[MIKROBUS_DC_PIN] = 0u;
    bus_spi_write_bytes(MIKROBUS_SPI, &cmd, 1u);
    MSS_SPI_clear_slave_select(MIKROBUS_SPI, MIKROBUS_SPI_SS);
}

static void ili_data(const uint8_t *d, uint32_t len)
{
    MSS_SPI_set_slave_select(MIKROBUS_SPI, MIKROBUS_SPI_SS);
    GPIO_BITBAND->GPIO_OUT[MIKROBUS_DC_PIN] = 1u;
    bus_spi_write_bytes(MIKROBUS_SPI, d, len);
    MSS_SPI_clear_slave_select(MIKROBUS_SPI, MIKROBUS_SPI_SS);
}

static void ili_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    uint8_t col[4] = { (uint8_t)(x0 >> 8), (uint8_t)x0, (uint8_t)(x1 >> 8), (uint8_t)x1 };
    uint8_t row[4] = { (uint8_t)(y0 >> 8), (uint8_t)y0, (uint8_t)(y1 >> 8), (uint8_t)y1 };
    ili_cmd(0x2Au); ili_data(col, 4u);
    ili_cmd(0x2Bu); ili_data(row, 4u);
    ili_cmd(0x2Cu);
}

static void ili_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb565)
{
    if (w == 0u || h == 0u) {
        return;
    }
    ili_window(x, y, (uint16_t)(x + w - 1u), (uint16_t)(y + h - 1u));

    uint8_t buf[384];
    uint8_t r = (uint8_t)((rgb565 >> 8) & 0xF8u);
    uint8_t g = (uint8_t)((rgb565 >> 3) & 0xFCu);
    uint8_t b = (uint8_t)((rgb565 << 3) & 0xF8u);

    for (uint32_t i = 0u; i < 128u; ++i) {
        buf[3u * i]      = r;
        buf[3u * i + 1u] = g;
        buf[3u * i + 2u] = b;
    }

    uint32_t rem = (uint32_t)w * (uint32_t)h;
    MSS_SPI_set_slave_select(MIKROBUS_SPI, MIKROBUS_SPI_SS);
    GPIO_BITBAND->GPIO_OUT[MIKROBUS_DC_PIN] = 1u;
    while (rem > 0u) {
        uint32_t n = (rem > 128u) ? 128u : rem;
        bus_spi_write_bytes(MIKROBUS_SPI, buf, n * 3u);
        rem -= n;
    }
    MSS_SPI_clear_slave_select(MIKROBUS_SPI, MIKROBUS_SPI_SS);
}

static void ili_draw_bitmap(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *rgb565)
{
    if (w == 0u || h == 0u || rgb565 == 0) {
        return;
    }
    ili_window(x, y, (uint16_t)(x + w - 1u), (uint16_t)(y + h - 1u));

    uint8_t  buf[384];
    uint32_t total = (uint32_t)w * (uint32_t)h;
    uint32_t pos   = 0u;

    MSS_SPI_set_slave_select(MIKROBUS_SPI, MIKROBUS_SPI_SS);
    GPIO_BITBAND->GPIO_OUT[MIKROBUS_DC_PIN] = 1u;
    while (pos < total) {
        uint32_t n = ((total - pos) > 128u) ? 128u : (total - pos);
        for (uint32_t i = 0u; i < n; ++i) {
            uint16_t c = rgb565[pos + i];
            buf[3u * i]      = (uint8_t)((c >> 8) & 0xF8u);
            buf[3u * i + 1u] = (uint8_t)((c >> 3) & 0xFCu);
            buf[3u * i + 2u] = (uint8_t)((c << 3) & 0xF8u);
        }
        bus_spi_write_bytes(MIKROBUS_SPI, buf, n * 3u);
        pos += n;
    }
    MSS_SPI_clear_slave_select(MIKROBUS_SPI, MIKROBUS_SPI_SS);
}

static const gfx_display_t s_ili_disp = {
    .width       = 320u,
    .height      = 480u,
    .title       = "ILI9488 Display (320x480)",
    .fill_rect   = ili_fill_rect,
    .draw_bitmap = ili_draw_bitmap
};

const gfx_display_t *ili9488_init(void)
{
    MSS_GPIO_config(MIKROBUS_RST_PIN, MSS_GPIO_OUTPUT_MODE);
    MSS_GPIO_config(MIKROBUS_DC_PIN,  MSS_GPIO_OUTPUT_MODE);
    MSS_GPIO_set_output(MIKROBUS_RST_PIN, 1u);
    MSS_GPIO_set_output(MIKROBUS_DC_PIN,  0u);

    MSS_SPI_init(MIKROBUS_SPI);
    MSS_SPI_configure_master_mode(MIKROBUS_SPI, MIKROBUS_SPI_SS, MSS_SPI_MODE0, 6u, 8u);

    MSS_GPIO_set_output(MIKROBUS_RST_PIN, 0u);
    bus_delay_ms(20u);
    MSS_GPIO_set_output(MIKROBUS_RST_PIN, 1u);
    bus_delay_ms(120u);

    ili_cmd(0x01u);
    bus_delay_ms(120u);

    static const uint8_t pwr1[]   = { 0x17u, 0x15u };
    static const uint8_t pwr2[]   = { 0x41u };
    static const uint8_t vcom[]   = { 0x00u, 0x12u, 0x80u };
    static const uint8_t madctl[] = { 0x48u };
    static const uint8_t pixfmt[] = { 0x66u };

    ili_cmd(0xC0u); ili_data(pwr1, sizeof(pwr1));
    ili_cmd(0xC1u); ili_data(pwr2, sizeof(pwr2));
    ili_cmd(0xC5u); ili_data(vcom, sizeof(vcom));
    ili_cmd(0x36u); ili_data(madctl, 1u);
    ili_cmd(0x3Au); ili_data(pixfmt, 1u);

    ili_cmd(0x11u);
    bus_delay_ms(120u);
    ili_cmd(0x29u);
    bus_delay_ms(25u);

    return &s_ili_disp;
}
