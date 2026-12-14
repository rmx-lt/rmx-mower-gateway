#pragma once

#include <stdint.h>
#include "esp_err.h"

/* Starts the bridge link (wiki Mower-Protocol §14.1). The other autopilot_link headers send only after this. */

/** The link's two tasks; main owns the numbers. Stacks in bytes. */
typedef struct {
    uint32_t rx_priority;
    uint32_t rx_stack;
    uint32_t tx_priority;
    uint32_t tx_stack;
} autopilot_link_tasks_t;

/** Open UART2 (921600 8N1, no RTS/CTS) and start the RX and TX tasks. Safe to call twice: the second does nothing. */
esp_err_t autopilot_link_init(const autopilot_link_tasks_t *tasks);
