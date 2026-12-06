#pragma once

#include "esp_err.h"

/* Modem control: the modem pins, the modem status and the start notice. F-REQ-003, F-REQ-004, F-REQ-010, F-REQ-011. */

/**
 * Put the modem pins in the safe state, then take the pin commands from the link and watch STATUS.
 * Never pulses PWRKEY by itself. Call it first in app_main. Safe to call twice.
 */
esp_err_t modem_control_init(void);

/** Tell the autopilot that the gateway started (STARTED). Call it once, after every feature is ready (DEC-010). */
esp_err_t modem_control_send_started(void);
