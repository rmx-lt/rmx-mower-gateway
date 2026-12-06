#pragma once

#include "esp_err.h"

/* Holds the bytes from the modem until the modem channel takes them. F-REQ-001, F-REQ-002. */

/** Open the modem UART and the link, and start the task that reads UART1 and sends on the modem channel. Safe to call twice. */
esp_err_t to_autopilot_buffer_start(void);
