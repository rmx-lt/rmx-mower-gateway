#pragma once

#include <stdbool.h>
#include "esp_err.h"

typedef enum {
    MODEM_OPERATION_DRIVER_PIN_PWRKEY,
    MODEM_OPERATION_DRIVER_PIN_FLIGHT,
    MODEM_OPERATION_DRIVER_PIN_DTR,
} modem_operation_driver_pin_t;

typedef struct {
    bool status;
    bool pwrkey;
    bool flight;
    bool dtr;
} modem_operation_driver_levels_t;

/** Never pulses PWRKEY. Safe to call twice: the second call changes no level. */
esp_err_t modem_operation_driver_open(void);

esp_err_t modem_operation_driver_write(modem_operation_driver_pin_t pin, bool high);

esp_err_t modem_operation_driver_read(modem_operation_driver_levels_t *out);
