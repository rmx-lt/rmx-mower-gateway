#pragma once

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "modem_data_driver.h"

/* Bytes from the modem. Call modem_data_driver_open first. */

/**
 * Read up to `cap` bytes the modem sent. Waits up to `timeout_ms` for the first byte; `*len` is the number read
 * (0 on ESP_ERR_TIMEOUT).
 */
esp_err_t modem_data_driver_rx_read(uint8_t *buf, size_t cap, size_t *len, uint32_t timeout_ms);
