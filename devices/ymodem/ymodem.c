#include "ymodem.h"
#include <string.h>

/* YMODEM Control Characters */
#define YM_SOH                  0x01u   /* 128-byte block header  */
#define YM_STX                  0x02u   /* 1024-byte block header */
#define YM_EOT                  0x04u   /* End of Transmission    */
#define YM_ACK                  0x06u   /* Acknowledge            */
#define YM_NAK                  0x15u   /* Negative Acknowledge   */
#define YM_CAN                  0x18u   /* Cancel transfer        */
#define YM_CRC_REQ              0x43u   /* ASCII 'C' (CRC-16 req) */

#define YM_HANDSHAKE_POLL_MS    1000u   /* Send 'C' every 1 s     */
#define YM_HANDSHAKE_TRIES      30u     /* Wait up to 30 s        */
#define YM_PACKET_TIMEOUT_MS    2500u   /* Inter-byte timeout     */
#define YM_BYTE_TIMEOUT_MS      1000u   /* Intra-packet byte wait */
#define YM_BATCH_END_WAIT_MS    1500u   /* Wait for final Block 0 */
#define YM_MAX_RETRIES          10u

uint16_t ymodem_crc16_ccitt(uint16_t crc, const uint8_t *data, uint32_t len)
{
    for (uint32_t i = 0u; i < len; ++i) {
        crc ^= (uint16_t)((uint16_t)data[i] << 8);
        for (uint8_t b = 0u; b < 8u; ++b) {
            if ((crc & 0x8000u) != 0u) {
                crc = (uint16_t)((crc << 1) ^ 0x1021u);
            } else {
                crc = (uint16_t)(crc << 1);
            }
        }
    }
    return crc;
}

static void drain_rx(const ymodem_io_t *io)
{
    uint8_t dummy = 0u;
    while (io->rx_byte(&dummy, 15u, io->user_ctx)) {
        ;
    }
}

static void send_abort(const ymodem_io_t *io)
{
    io->tx_byte(YM_CAN, io->user_ctx);
    io->tx_byte(YM_CAN, io->user_ctx);
}

/* Returns: 1 = valid block in `buf` (`*out_len` = 128 or 1024), 0 = EOT, -1 = timeout/corrupt, -2 = CAN abort */
static int read_packet(const ymodem_io_t *io,
                       uint8_t            first_wait_sec,
                       uint8_t           *buf,
                       uint32_t          *out_len,
                       uint8_t           *out_seq)
{
    uint8_t hdr = 0u;
    uint32_t wait_ms = (first_wait_sec != 0u) ? ((uint32_t)first_wait_sec * 1000u) : YM_PACKET_TIMEOUT_MS;

    if (!io->rx_byte(&hdr, wait_ms, io->user_ctx)) {
        return -1;
    }

    uint32_t plen = 0u;
    if (hdr == YM_SOH) {
        plen = 128u;
    } else if (hdr == YM_STX) {
        plen = 1024u;
    } else if (hdr == YM_EOT) {
        return 0;
    } else if (hdr == YM_CAN) {
        uint8_t second = 0u;
        if (io->rx_byte(&second, 500u, io->user_ctx) && second == YM_CAN) {
            return -2;
        }
        return -1;
    } else {
        return -1;
    }

    uint8_t seq  = 0u;
    uint8_t comp = 0u;
    if (!io->rx_byte(&seq, YM_BYTE_TIMEOUT_MS, io->user_ctx) ||
        !io->rx_byte(&comp, YM_BYTE_TIMEOUT_MS, io->user_ctx)) {
        return -1;
    }

    for (uint32_t i = 0u; i < plen; ++i) {
        if (!io->rx_byte(&buf[i], YM_BYTE_TIMEOUT_MS, io->user_ctx)) {
            return -1;
        }
    }

    uint8_t crc_hi = 0u;
    uint8_t crc_lo = 0u;
    if (!io->rx_byte(&crc_hi, YM_BYTE_TIMEOUT_MS, io->user_ctx) ||
        !io->rx_byte(&crc_lo, YM_BYTE_TIMEOUT_MS, io->user_ctx)) {
        return -1;
    }

    if ((uint8_t)(seq + comp) != 0xFFu) {
        return -1;
    }

    uint16_t rx_crc   = (uint16_t)(((uint16_t)crc_hi << 8) | crc_lo);
    uint16_t calc_crc = ymodem_crc16_ccitt(0x0000u, buf, plen);
    if (rx_crc != calc_crc) {
        return -1;
    }

    *out_len = plen;
    *out_seq = seq;
    return 1;
}

static void parse_block0(const uint8_t *buf, uint32_t plen, char *name_out, uint32_t *size_out)
{
    uint32_t i = 0u;
    uint32_t n = 0u;

    /* Extract basename if sender included directory slashes */
    uint32_t start = 0u;
    while (i < plen && buf[i] != '\0') {
        if (buf[i] == '/' || buf[i] == '\\') {
            start = i + 1u;
        }
        i++;
    }

    for (uint32_t k = start; k < i && n < (YMODEM_FILE_NAME_MAX - 1u); ++k) {
        name_out[n++] = (char)buf[k];
    }
    name_out[n] = '\0';

    /* Advance past filename NUL terminator to parse decimal file length */
    uint32_t fsize = 0u;
    if (i < plen) {
        i++;
        while (i < plen && buf[i] == ' ') {
            i++;
        }
        while (i < plen && buf[i] >= '0' && buf[i] <= '9') {
            fsize = (fsize * 10u) + (uint32_t)(buf[i] - '0');
            i++;
        }
    }
    *size_out = fsize;
}

ymodem_status_t ymodem_receive(const ymodem_io_t *io, ymodem_result_t *result)
{
    static uint8_t s_pkt[1024];

    if (io == NULL || io->rx_byte == NULL || io->tx_byte == NULL) {
        return YMODEM_ERR_PARAM;
    }

    ymodem_result_t res;
    memset(&res, 0, sizeof(res));

    /* 1. Handshake Phase: Poll with 'C' (0x43) until Block 0 arrives */
    uint32_t plen = 0u;
    uint8_t  seq  = 0u;
    bool     got_block0 = false;

    for (uint32_t attempt = 0u; attempt < YM_HANDSHAKE_TRIES; ++attempt) {
        io->tx_byte(YM_CRC_REQ, io->user_ctx);
        int rc = read_packet(io, 1u, s_pkt, &plen, &seq);
        if (rc == -2) {
            return YMODEM_ERR_ABORTED;
        }
        if (rc == 1 && seq == 0u) {
            got_block0 = true;
            break;
        }
        if (rc == -1 && attempt > 0u) {
            drain_rx(io);
        }
    }

    if (!got_block0) {
        return YMODEM_ERR_TIMEOUT;
    }

    parse_block0(s_pkt, plen, res.filename, &res.declared_size);
    if (res.filename[0] == '\0') {
        /* Empty batch header -> nothing to transfer */
        io->tx_byte(YM_ACK, io->user_ctx);
        if (result != NULL) { *result = res; }
        return YMODEM_ERR_HEADER;
    }

    if (io->on_begin != NULL && !io->on_begin(res.filename, res.declared_size, io->user_ctx)) {
        send_abort(io);
        return YMODEM_ERR_STORAGE;
    }

    /* Acknowledge Block 0 and immediately request data blocks in CRC-16 mode */
    io->tx_byte(YM_ACK, io->user_ctx);
    io->tx_byte(YM_CRC_REQ, io->user_ctx);

    /* 2. Data Phase: Receive 128B / 1024B packets starting at sequence 1 */
    uint8_t  expected_seq = 1u;
    uint32_t consec_err   = 0u;

    while (1) {
        int rc = read_packet(io, 0u, s_pkt, &plen, &seq);

        if (rc == -2) {
            return YMODEM_ERR_ABORTED;
        }

        if (rc == 0) {
            /* EOT received: ACK it, then handle either a 2nd EOT or trailing empty Block 0 */
            io->tx_byte(YM_ACK, io->user_ctx);
            io->tx_byte(YM_CRC_REQ, io->user_ctx);

            for (uint8_t end_step = 0u; end_step < 2u; ++end_step) {
                int end_rc = read_packet(io, 2u, s_pkt, &plen, &seq);
                if (end_rc == 0) {
                    /* Sender used two-stage EOT -> ACK and ask for final Block 0 */
                    io->tx_byte(YM_ACK, io->user_ctx);
                    io->tx_byte(YM_CRC_REQ, io->user_ctx);
                } else if (end_rc == 1 && seq == 0u) {
                    /* End-of-batch empty Block 0 -> final ACK! */
                    io->tx_byte(YM_ACK, io->user_ctx);
                    break;
                } else {
                    /* Lax sender stopped right after EOT ACK -> transfer is already complete */
                    break;
                }
            }
            break;
        }

        if (rc == 1) {
            if (seq == expected_seq) {
                consec_err = 0u;
                uint32_t write_len = plen;
                if (res.declared_size > 0u) {
                    if (res.received_bytes >= res.declared_size) {
                        write_len = 0u;
                    } else if ((res.received_bytes + write_len) > res.declared_size) {
                        write_len = res.declared_size - res.received_bytes;
                    }
                }

                if (write_len > 0u) {
                    if (io->on_data != NULL &&
                        !io->on_data(res.received_bytes, s_pkt, write_len, io->user_ctx)) {
                        send_abort(io);
                        return YMODEM_ERR_STORAGE;
                    }
                    res.file_crc16      = ymodem_crc16_ccitt(res.file_crc16, s_pkt, write_len);
                    res.received_bytes += write_len;
                }

                res.packets_ok++;
                expected_seq++;
                io->tx_byte(YM_ACK, io->user_ctx);
                continue;
            } else if (seq == (uint8_t)(expected_seq - 1u)) {
                /* Sender missed our previous ACK -> re-ACK duplicate without writing twice */
                io->tx_byte(YM_ACK, io->user_ctx);
                continue;
            } else {
                /* Fatal sequence desynchronization */
                send_abort(io);
                return YMODEM_ERR_HEADER;
            }
        }

        /* Corrupt packet or inter-packet timeout -> drain line and send NAK */
        consec_err++;
        res.retries++;
        drain_rx(io);
        if (consec_err >= YM_MAX_RETRIES) {
            send_abort(io);
            return YMODEM_ERR_RETRIES;
        }
        io->tx_byte(YM_NAK, io->user_ctx);
    }

    if (io->on_end != NULL && !io->on_end(res.received_bytes, res.file_crc16, io->user_ctx)) {
        return YMODEM_ERR_STORAGE;
    }

    if (result != NULL) {
        *result = res;
    }
    return YMODEM_OK;
}

const char *ymodem_status_str(ymodem_status_t st)
{
    switch (st) {
        case YMODEM_OK:          return "OK";
        case YMODEM_ERR_TIMEOUT: return "HANDSHAKE_TIMEOUT";
        case YMODEM_ERR_ABORTED: return "SENDER_ABORTED";
        case YMODEM_ERR_RETRIES: return "MAX_RETRIES_EXCEEDED";
        case YMODEM_ERR_HEADER:  return "INVALID_BLOCK0_OR_SEQ";
        case YMODEM_ERR_STORAGE: return "FLASH_WRITE_ERROR";
        default:                 return "INVALID_PARAM";
    }
}
