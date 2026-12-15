#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "framing.h"

typedef struct {
    uint8_t len;
    uint8_t data[FRAMING_PAYLOAD_MAX];
} fake_frame_t;

bool fake_framing_take(framing_channel_t channel, fake_frame_t *out, uint32_t timeout_ms);

/** Call it from one task only, as framing_rx is one task. */
void fake_framing_deliver(framing_channel_t channel, const uint8_t *payload, size_t len);
