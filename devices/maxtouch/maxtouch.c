#include "maxtouch.h"
#include "bus_io.h"
#include "board_pins.h"

static uint8_t  s_addr      = 0x4Au;
static uint16_t s_screen_w  = 320u;
static uint16_t s_screen_h  = 480u;
static uint16_t s_t5_reg    = 0u;
static uint8_t  s_t5_len    = 8u;
static uint8_t  s_t100_base = 0u;
static uint8_t  s_t100_end  = 0u;
static uint16_t s_wire_xmax = 479u;
static uint16_t s_wire_ymax = 319u;
static uint8_t  s_div       = 0u;

static int read_mxt(uint16_t reg, uint8_t *buf, uint16_t len)
{
    uint8_t le[2] = { (uint8_t)(reg & 0xFFu), (uint8_t)(reg >> 8) };
    return bus_i2c0_transfer(s_addr, le, 2u, buf, len);
}

static uint16_t map_axis(uint16_t val, uint16_t in_max, uint16_t out_size)
{
    if (in_max == 0u || out_size <= 1u) { return 0u; }
    if (val > in_max) { val = in_max; }
    return (uint16_t)(((uint32_t)val * (uint32_t)(out_size - 1u)) / (uint32_t)in_max);
}

int maxtouch_init(uint16_t screen_w, uint16_t screen_h)
{
    uint8_t hdr[7];
    s_screen_w = screen_w;
    s_screen_h = screen_h;
    s_t5_reg   = 0u;

    MSS_GPIO_config(MIKROBUS_INT_PIN, MSS_GPIO_INPUT_MODE);
    bus_i2c0_init();
    bus_delay_ms(40u);

    if (read_mxt(0x0000u, hdr, 7u) != 0) {
        s_addr = 0x4Bu;
        if (read_mxt(0x0000u, hdr, 7u) != 0) {
            return -1;
        }
    }

    uint8_t  count   = hdr[6];
    uint16_t t100_rg = 0u;
    uint8_t  rid     = 1u;

    for (uint8_t i = 0u; i < count && i < 48u; ++i) {
        uint8_t d[6];
        if (read_mxt((uint16_t)(0x0007u + i * 6u), d, 6u) != 0) { return -2; }
        uint16_t start = (uint16_t)d[1] | ((uint16_t)d[2] << 8);
        uint8_t  rids  = (uint8_t)((d[4] + 1u) * d[5]);

        if (d[0] == 5u) {
            s_t5_reg = start;
            s_t5_len = d[3];
        } else if (d[0] == 100u && rids > 2u) {
            t100_rg     = start;
            s_t100_base = (uint8_t)(rid + 2u);
            s_t100_end  = (uint8_t)(rid + rids - 1u);
        }
        rid = (uint8_t)(rid + rids);
    }

    if (s_t5_reg == 0u) {
        return -3;
    }

    if (t100_rg != 0u) {
        uint8_t cfg1 = 0u, xr[2] = {0}, yr[2] = {0};
        (void)read_mxt((uint16_t)(t100_rg + 1u), &cfg1, 1u);
        if (read_mxt((uint16_t)(t100_rg + 13u), xr, 2u) == 0 &&
            read_mxt((uint16_t)(t100_rg + 24u), yr, 2u) == 0) {
            uint16_t rx = (uint16_t)xr[0] | ((uint16_t)xr[1] << 8);
            uint16_t ry = (uint16_t)yr[0] | ((uint16_t)yr[1] << 8);
            if (rx == 0u) { rx = 1023u; }
            if (ry == 0u) { ry = 1023u; }
            if ((cfg1 & (1u << 5)) != 0u) {
                s_wire_xmax = ry;
                s_wire_ymax = rx;
            } else {
                s_wire_xmax = rx;
                s_wire_ymax = ry;
            }
        }
    }

    uint8_t flush[12];
    for (uint8_t i = 0u; i < 24u; ++i) {
        if (read_mxt(s_t5_reg, flush, 8u) != 0 || flush[0] == 0xFFu) { break; }
    }
    return 0;
}

bool maxtouch_read(gfx_touch_t *out)
{
    if (out == 0 || s_t5_reg == 0u) {
        return false;
    }

    bool irq_low = ((MSS_GPIO_get_inputs() & MIKROBUS_INT_MASK) == 0u);
    s_div++;
    if (!irq_low && ((s_div & 0x03u) != 0u)) {
        return false;
    }

    uint8_t msg[12];
    uint8_t len = (s_t5_len >= 6u && s_t5_len <= sizeof(msg)) ? s_t5_len : 8u;
    bool updated = false;

    for (uint8_t i = 0u; i < 12u; ++i) {
        if (read_mxt(s_t5_reg, msg, len) != 0 || msg[0] == 0xFFu || msg[0] == 0x00u) {
            break;
        }
        if (msg[0] == s_t100_base) {
            uint8_t  st  = msg[1];
            uint8_t  evt = (uint8_t)(st & 0x0Fu);
            uint16_t wx  = (uint16_t)msg[2] | ((uint16_t)msg[3] << 8);
            uint16_t wy  = (uint16_t)msg[4] | ((uint16_t)msg[5] << 8);

            if (s_wire_xmax > s_wire_ymax && s_screen_h > s_screen_w) {
                uint16_t px = map_axis(wy, s_wire_ymax, s_screen_w);
                uint16_t py = map_axis(wx, s_wire_xmax, s_screen_h);
                out->x = (uint16_t)((s_screen_w - 1u) - px);
                out->y = py;
            } else {
                out->x = map_axis(wx, s_wire_xmax, s_screen_w);
                out->y = map_axis(wy, s_wire_ymax, s_screen_h);
            }
            out->pressed = ((st & 0x80u) != 0u) && (evt != 5u) && (evt != 6u);
            updated = true;
        }
        if (((MSS_GPIO_get_inputs() & MIKROBUS_INT_MASK) != 0u)) {
            break;
        }
    }
    return updated;
}
