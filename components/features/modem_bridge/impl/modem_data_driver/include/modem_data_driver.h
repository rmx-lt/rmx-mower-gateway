#pragma once

#include "esp_err.h"

/** Safe to call twice. */
esp_err_t modem_data_driver_open(void);
