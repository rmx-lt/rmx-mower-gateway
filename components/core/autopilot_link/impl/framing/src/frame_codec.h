#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The channels and FRAME_PAYLOAD_MAX copy framing.h, which needs ESP-IDF: the host tests build this codec without it. */
#define FRAME_CHANNEL_MODEM 0x01
#define FRAME_CHANNEL_CONTROL 0x02
#define FRAME_PAYLOAD_MAX 251
#define FRAME_RAW_SIZE(payload_len) (1 + (payload_len) + 2)            /* channel, payload, CRC-16 */
#define FRAME_WIRE_SIZE(payload_len) (FRAME_RAW_SIZE(payload_len) + 2) /* one COBS byte, the closing 0x00 */
#define FRAME_RAW_MAX FRAME_RAW_SIZE(FRAME_PAYLOAD_MAX)
#define FRAME_WIRE_MAX FRAME_WIRE_SIZE(FRAME_PAYLOAD_MAX)

uint16_t frame_crc16(const uint8_t *data, size_t len);

/** `out` holds `len` + 1 bytes. */
size_t frame_cobs_encode(const uint8_t *in, size_t len, uint8_t *out);

/** `out` holds `len` bytes. */
int frame_cobs_decode(const uint8_t *in, size_t len, uint8_t *out);

size_t frame_encode(uint8_t channel, const uint8_t *payload, size_t len, uint8_t *out, size_t cap);

typedef enum {
    FRAME_PENDING,
    FRAME_OK,
    FRAME_EMPTY,
    FRAME_ERR_COBS,
    FRAME_ERR_LENGTH,
    FRAME_ERR_CRC,
    FRAME_ERR_CHANNEL,
} frame_result_t;

/** Set only on FRAME_OK. `payload` points into the deframer: it is valid until the next push. */
typedef struct {
    uint8_t channel;
    const uint8_t *payload;
    size_t len;
} frame_t;

typedef struct {
    uint8_t buf[FRAME_RAW_MAX + 1]; /* COBS adds one byte */
    uint8_t raw[FRAME_RAW_MAX + 1];
    size_t len;
    bool overflow;
} frame_deframer_t;

void frame_deframer_init(frame_deframer_t *d);

frame_result_t frame_deframer_push(frame_deframer_t *d, uint8_t byte, frame_t *out);
