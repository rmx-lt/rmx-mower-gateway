#pragma once

#include <stddef.h>
#include "esp_err.h"

/*
 * PAUSE and RESUME from the free space of the to-modem buffer (wiki Mower-Protocol §14.4): PAUSE when 2048 bytes
 * or fewer are free, RESUME when the buffer is half empty again. The link starts not paused. F-REQ-002.
 */

/** Open the link for flow control and set the buffer size, in bytes (more than 4096). Safe to call twice. */
esp_err_t flow_control_init(size_t capacity);

/** Tell the free space after each change; sends PAUSE or RESUME when a threshold is crossed. */
esp_err_t flow_control_update(size_t free_bytes);
