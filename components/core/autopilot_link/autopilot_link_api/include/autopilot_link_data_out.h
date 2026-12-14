#pragma once

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

/** Safe to call twice. */
esp_err_t autopilot_link_data_out_init(void);

/**
 * Sends the bytes unchanged and in order. Blocks up to `timeout_ms` for space; `*sent` counts the bytes taken
 * (fewer on ESP_ERR_TIMEOUT).
 */
esp_err_t autopilot_link_data_out_send(const uint8_t *data, size_t len, uint32_t timeout_ms, size_t *sent);
