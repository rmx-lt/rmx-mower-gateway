#pragma once

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

/*
 * Frames on UART2 (wiki Mower-Protocol §14.1, DEC-007): COBS(channel | payload | CRC-16), then 0x00.
 * One RX task checks the frames and drops bad ones; one TX task sends control frames before modem frames.
 * No close yet: no component owns recovery. F-REQ-007, F-REQ-008.
 */

#define FRAMING_PAYLOAD_MAX 251 /**< largest payload of one frame */

/** The channels, with their values on the link. */
typedef enum {
    FRAMING_CHANNEL_MODEM = 0x01,
    FRAMING_CHANNEL_CONTROL = 0x02,
} framing_channel_t;

/** Receives the payload of one checked frame of its channel. Runs in the RX task: return quickly, never block. */
typedef void (*framing_receiver_t)(const uint8_t *payload, size_t len, void *ctx);

/** Open UART2 (921600 8N1, no RTS/CTS) and start the RX and TX tasks. Safe to call twice. */
esp_err_t framing_open(void);

/**
 * Queue one frame of `len` bytes (1 to FRAMING_PAYLOAD_MAX) on `channel`. Blocks up to `timeout_ms` for queue space;
 * ESP_ERR_TIMEOUT when there is none.
 */
esp_err_t framing_write(framing_channel_t channel, const uint8_t *payload, size_t len, uint32_t timeout_ms);

/** Set the one receiver of `channel`. Frames of a channel with no receiver are dropped. */
esp_err_t framing_ioctl_set_receiver(framing_channel_t channel, framing_receiver_t receiver, void *ctx);
