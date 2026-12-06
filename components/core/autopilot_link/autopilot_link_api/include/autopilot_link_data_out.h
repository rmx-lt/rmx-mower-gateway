#pragma once

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

/* Modem bytes to the autopilot on the modem channel (wiki Mower-Protocol §14.2). F-REQ-001, F-REQ-007. */

/** Open the bridge link and the modem channel. Safe to call twice. */
esp_err_t autopilot_link_data_out_init(void);

/**
 * Send `len` modem bytes, unchanged and in order; the link splits them into frames. Control frames go first.
 * Blocks up to `timeout_ms` for space; `*sent` is the number of bytes taken (fewer on ESP_ERR_TIMEOUT).
 */
esp_err_t autopilot_link_data_out_send(const uint8_t *data, size_t len, uint32_t timeout_ms, size_t *sent);
