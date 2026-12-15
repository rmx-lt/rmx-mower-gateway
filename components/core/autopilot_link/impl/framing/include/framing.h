#pragma once

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#define FRAMING_PAYLOAD_MAX 251

typedef enum {
    FRAMING_CHANNEL_MODEM = 0x01,
    FRAMING_CHANNEL_CONTROL = 0x02,
} framing_channel_t;

/**
 * Receives the payload of one checked frame of its channel. Runs in the RX task: return quickly, never block.
 * `payload` is valid only until the receiver returns.
 */
typedef void (*framing_receiver_t)(const uint8_t *payload, size_t len, void *ctx);

/**
 * `len` is 1 to FRAMING_PAYLOAD_MAX. Blocks up to `timeout_ms` for queue space: ESP_ERR_TIMEOUT when there is
 * none, ESP_ERR_INVALID_STATE before the open.
 */
esp_err_t framing_write(framing_channel_t channel, const uint8_t *payload, size_t len, uint32_t timeout_ms);

/** Frames of a channel with no receiver are dropped. */
esp_err_t framing_ioctl_set_receiver(framing_channel_t channel, framing_receiver_t receiver, void *ctx);
