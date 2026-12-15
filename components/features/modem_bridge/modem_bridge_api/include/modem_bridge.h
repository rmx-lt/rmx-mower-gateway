#pragma once

#include <stdint.h>
#include "esp_err.h"

/** Stacks in bytes. */
typedef struct {
    uint32_t to_modem_priority;
    uint32_t to_modem_stack;
    uint32_t to_autopilot_priority;
    uint32_t to_autopilot_stack;
} modem_bridge_tasks_t;

/** Safe to call twice. Bytes from before the call are lost. */
esp_err_t modem_bridge_init(const modem_bridge_tasks_t *tasks);
