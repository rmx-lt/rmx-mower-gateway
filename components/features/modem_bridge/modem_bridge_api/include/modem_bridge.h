#pragma once

#include <stdint.h>
#include "esp_err.h"

/* The modem bridge: copies the modem bytes between UART1 and the modem channel, unchanged. */

/** The bridge's two tasks; main owns the numbers. Stacks in bytes. */
typedef struct {
    uint32_t to_modem_priority;
    uint32_t to_modem_stack;
    uint32_t to_autopilot_priority;
    uint32_t to_autopilot_stack;
} modem_bridge_tasks_t;

/**
 * Open the modem UART, start both buffers and their tasks, and take the modem bytes from the link.
 * Safe to call twice. Bytes from before the call are lost (wiki Mower-Protocol §14.5).
 */
esp_err_t modem_bridge_init(const modem_bridge_tasks_t *tasks);
