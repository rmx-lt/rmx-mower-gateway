#include "frame_codec.h"

uint16_t frame_crc16(const uint8_t *data, size_t len)
{
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < len; i++) {
        crc ^= (uint16_t)data[i] << 8;
        for (int b = 0; b < 8; b++) {
            crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021) : (uint16_t)(crc << 1);
        }
    }
    return crc;
}

size_t frame_cobs_encode(const uint8_t *in, size_t len, uint8_t *out)
{
    if (in == NULL || out == NULL || len == 0 || len > FRAME_RAW_MAX) {
        return 0;
    }
    size_t code_at = 0, w = 1;
    uint8_t code = 1;
    for (size_t i = 0; i < len; i++) {
        if (in[i] == 0) {
            out[code_at] = code;
            code_at = w++;
            code = 1;
        } else {
            out[w++] = in[i];
            code++;
        }
    }
    out[code_at] = code;
    return w;
}

int frame_cobs_decode(const uint8_t *in, size_t len, uint8_t *out)
{
    if (in == NULL || out == NULL || len == 0) {
        return -1;
    }
    size_t r = 0, w = 0;
    while (r < len) {
        uint8_t code = in[r++];
        if (code == 0 || (size_t)(code - 1) > len - r) {
            return -1;
        }
        for (uint8_t i = 1; i < code; i++) {
            if (in[r] == 0) {
                return -1;
            }
            out[w++] = in[r++];
        }
        if (code < 0xFF && r < len) {
            out[w++] = 0;
        }
    }
    return (int)w;
}

size_t frame_encode(uint8_t channel, const uint8_t *payload, size_t len, uint8_t *out, size_t cap)
{
    if ((channel != FRAME_CHANNEL_MODEM && channel != FRAME_CHANNEL_CONTROL) || payload == NULL || len == 0 ||
        len > FRAME_PAYLOAD_MAX || out == NULL) {
        return 0;
    }
    uint8_t raw[FRAME_RAW_MAX];
    raw[0] = channel;
    for (size_t i = 0; i < len; i++) {
        raw[1 + i] = payload[i];
    }
    uint16_t crc = frame_crc16(raw, 1 + len);
    raw[1 + len] = (uint8_t)crc;
    raw[2 + len] = (uint8_t)(crc >> 8);
    if (cap < FRAME_WIRE_SIZE(len)) {
        return 0;
    }
    size_t n = frame_cobs_encode(raw, FRAME_RAW_SIZE(len), out);
    out[n++] = 0x00;
    return n;
}

void frame_deframer_init(frame_deframer_t *d)
{
    d->len = 0;
    d->overflow = false;
}

frame_result_t frame_deframer_push(frame_deframer_t *d, uint8_t byte, frame_t *out)
{
    if (byte != 0x00) {
        if (d->len < sizeof d->buf) {
            d->buf[d->len++] = byte;
        } else {
            d->overflow = true;
        }
        return FRAME_PENDING;
    }
    size_t n = d->len;
    bool overflow = d->overflow;
    d->len = 0;
    d->overflow = false;
    if (n == 0 && !overflow) {
        return FRAME_EMPTY;
    }
    if (overflow) {
        return FRAME_ERR_LENGTH;
    }
    int raw_len = frame_cobs_decode(d->buf, n, d->raw);
    if (raw_len < 0) {
        return FRAME_ERR_COBS;
    }
    if (raw_len < FRAME_RAW_SIZE(1) || raw_len > FRAME_RAW_MAX) {
        return FRAME_ERR_LENGTH;
    }
    size_t body = (size_t)raw_len - 2;
    uint16_t want = (uint16_t)(d->raw[body] | (d->raw[body + 1] << 8));
    if (frame_crc16(d->raw, body) != want) {
        return FRAME_ERR_CRC;
    }
    if (d->raw[0] != FRAME_CHANNEL_MODEM && d->raw[0] != FRAME_CHANNEL_CONTROL) {
        return FRAME_ERR_CHANNEL;
    }
    out->channel = d->raw[0];
    out->payload = d->raw + 1;
    out->len = body - 1;
    return FRAME_OK;
}
