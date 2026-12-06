#pragma once

#include "esp_err.h"

/* The modem bridge: copies the modem bytes between UART1 and the modem channel, unchanged. F-REQ-001, F-REQ-002. */

/**
 * Open the modem UART, start both buffers and their tasks, and take the modem bytes from the link.
 * Safe to call twice. Bytes from before the call are lost (wiki Mower-Protocol §14.5).
 */
esp_err_t modem_bridge_init(void);
