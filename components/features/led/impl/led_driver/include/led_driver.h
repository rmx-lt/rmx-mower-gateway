#pragma once

#include <stdbool.h>
#include "esp_err.h"

/** Safe to call twice. */
esp_err_t led_driver_open(void);

esp_err_t led_driver_write(bool on);
