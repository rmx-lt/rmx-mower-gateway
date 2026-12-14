#pragma once

#include <stdint.h>
#include "esp_err.h"

/* Holds the bytes from the modem until the modem channel takes them. */

/**
 * Open the modem UART and start the task that reads UART1 and sends on the modem channel. The task gets
 * `task_priority` and `task_stack` (bytes). Safe to call twice.
 */
esp_err_t to_autopilot_buffer_start(uint32_t task_priority, uint32_t task_stack);
