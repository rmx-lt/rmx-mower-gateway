#pragma once

#include <stdbool.h>
#include "esp_err.h"

/*
 * The modem pins: PWRKEY (GPIO 4), FLIGHT (25), DTR (32) out, STATUS (34) in. No close yet: no component owns
 * recovery. F-REQ-003, F-REQ-004, F-REQ-011.
 */

/** The output pins. */
typedef enum {
    MODEM_OPERATION_DRIVER_PIN_PWRKEY,
    MODEM_OPERATION_DRIVER_PIN_FLIGHT,
    MODEM_OPERATION_DRIVER_PIN_DTR,
} modem_operation_driver_pin_t;

/** The levels of all modem pins, true = high. */
typedef struct {
    bool status;
    bool pwrkey;
    bool flight;
    bool dtr;
} modem_operation_driver_levels_t;

/**
 * Configure the pins in the safe state: PWRKEY low, FLIGHT high, DTR low. Never pulses PWRKEY.
 * Safe to call twice: the second call changes no level.
 */
esp_err_t modem_operation_driver_open(void);

/** Set one output pin. */
esp_err_t modem_operation_driver_write(modem_operation_driver_pin_t pin, bool high);

/** Read STATUS and the levels the outputs hold. */
esp_err_t modem_operation_driver_read(modem_operation_driver_levels_t *out);
