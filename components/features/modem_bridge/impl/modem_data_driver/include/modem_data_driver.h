#pragma once

#include "esp_err.h"

/*
 * The modem's data link on UART1 (TX 27, RX 26, 115200 8N1, no flow control). Passes the bytes unchanged and never
 * logs them (NF-REQ-004). No close yet: no component owns recovery. F-REQ-001.
 */

/** Open UART1. Safe to call twice: the second call does nothing. */
esp_err_t modem_data_driver_open(void);
