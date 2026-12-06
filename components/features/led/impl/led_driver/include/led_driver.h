#pragma once

#include <stdbool.h>
#include "esp_err.h"

/* The blue user LED on GPIO 12, on when high. GPIO 12 is a strapping pin: it stays low at reset. F-REQ-005. */

/** Configure GPIO 12 as an output, low (LED off). Safe to call twice. No close yet: no component owns recovery. */
esp_err_t led_driver_open(void);

/** Turn the LED on or off. */
esp_err_t led_driver_write(bool on);
