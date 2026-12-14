#pragma once

/* Pure frame codec: COBS, CRC-16/CCITT-FALSE and the deframer. No ESP-IDF header.
 * A frame is COBS(channel | payload | CRC-16 little-endian), then 0x00 (wiki Mower-Protocol §14.1). */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define FRAME_CHANNEL_MODEM 0x01   /* same values as framing_channel_t in framing.h; framing.c checks them */
#define FRAME_CHANNEL_CONTROL 0x02
#define FRAME_PAYLOAD_MAX 251      /* same as FRAMING_PAYLOAD_MAX */
#define FRAME_RAW_MAX 254          /* channel + payload + CRC before COBS */
#define FRAME_WIRE_MAX 256         /* the largest frame on the wire, with its 0x00 */

/** CRC-16/CCITT-FALSE: polynomial 0x1021, initial value 0xFFFF, no reflection, no final XOR. */
uint16_t frame_crc16(const uint8_t *data, size_t len);

/** COBS-encode `len` bytes (1 to 254) into `out`, which holds len + 1 bytes. Returns the bytes written, 0 on bad `len`. */
size_t frame_cobs_encode(const uint8_t *in, size_t len, uint8_t *out);

/** COBS-decode `len` bytes (no 0x00 inside) into `out`, which holds `len` bytes. Returns the bytes written, -1 if invalid. */
int frame_cobs_decode(const uint8_t *in, size_t len, uint8_t *out);

/** Build one frame, with its 0x00, into `out`. Returns the bytes written, 0 for a bad channel or length, or a small `cap`. */
size_t frame_encode(uint8_t channel, const uint8_t *payload, size_t len, uint8_t *out, size_t cap);

typedef enum {
    FRAME_PENDING,     /**< no 0x00 yet */
    FRAME_OK,          /**< a good frame is in the `frame_t` */
    FRAME_EMPTY,       /**< 0x00 with nothing before it: skipped */
    FRAME_ERR_COBS,
    FRAME_ERR_LENGTH,  /**< fewer than 4 or more than 254 bytes after decoding */
    FRAME_ERR_CRC,
    FRAME_ERR_CHANNEL,
} frame_result_t;

/** A checked frame. `payload` points into the deframer and is valid until the next push. */
typedef struct {
    uint8_t channel;
    const uint8_t *payload;
    size_t len;
} frame_t;

typedef struct {
    uint8_t buf[FRAME_RAW_MAX + 1]; /* the bytes since the last 0x00: at most 255 encoded */
    uint8_t raw[FRAME_RAW_MAX + 1];
    size_t len;
    bool overflow;
} frame_deframer_t;

void frame_deframer_init(frame_deframer_t *d);

/** Feed one byte of the stream. Only FRAME_OK fills `out`. */
frame_result_t frame_deframer_push(frame_deframer_t *d, uint8_t byte, frame_t *out);
