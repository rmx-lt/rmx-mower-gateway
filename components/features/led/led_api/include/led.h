#pragma once

#include "esp_err.h"

/* The user LED, set by the autopilot. F-REQ-005. */

/** Turn the LED off, then take LED_SET from the link and report the LED in STATUS. Safe to call twice. */
esp_err_t led_init(void);
