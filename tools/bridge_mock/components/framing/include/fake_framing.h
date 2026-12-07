#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "framing.h"

/* The autopilot's end of the fake framing: what the gateway sends, and what the autopilot sends to it. */

typedef struct {
    uint8_t len;
    uint8_t data[FRAMING_PAYLOAD_MAX];
} fake_frame_t;

/** Take the next frame the gateway queued on `channel`, waiting up to `timeout_ms`. */
bool fake_framing_take(framing_channel_t channel, fake_frame_t *out, uint32_t timeout_ms);

/** Hand one payload to the receiver of `channel`, as framing_rx does with a checked frame. Call it from one task. */
void fake_framing_deliver(framing_channel_t channel, const uint8_t *payload, size_t len);
