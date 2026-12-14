#pragma once

#include <stdint.h>
#include "esp_err.h"

typedef struct {
    uint32_t rx_priority;
    uint32_t rx_stack;
    uint32_t tx_priority;
    uint32_t tx_stack;
} autopilot_link_tasks_t;

/** Safe to call twice. */
esp_err_t autopilot_link_init(const autopilot_link_tasks_t *tasks);
