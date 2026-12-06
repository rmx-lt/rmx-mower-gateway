#pragma once

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "modem_data_driver.h"

/* Bytes to the modem. Call modem_data_driver_open first. */

/** Write `len` bytes to the modem, in order. Blocks until all are in the UART's TX buffer. */
esp_err_t modem_data_driver_tx_write(const uint8_t *data, size_t len);
