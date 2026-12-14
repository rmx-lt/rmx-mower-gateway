#pragma once

#include <stdint.h>
#include "esp_err.h"

/* Modem control: the modem pins, the modem status and the start notice. */

/**
 * Put the modem pins in the safe state, then take the pin commands from the link and watch STATUS.
 * Never pulses PWRKEY by itself. Call it right after autopilot_link_init. Its task gets `task_priority` and `task_stack` (bytes).
 * Safe to call twice.
 */
esp_err_t modem_control_init(uint32_t task_priority, uint32_t task_stack);

/** Tell the autopilot that the gateway started (STARTED). Call it once, after every feature is ready. */
esp_err_t modem_control_send_started(void);
