#pragma once

#include <stdint.h>
#include "esp_err.h"

/** Never pulses PWRKEY. Call it right after autopilot_link_init. Safe to call twice. */
esp_err_t modem_control_init(uint32_t task_priority, uint32_t task_stack);

/** Call it once, after every feature is ready. */
esp_err_t modem_control_send_started(void);
