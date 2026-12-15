#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

typedef enum {
    AUTOPILOT_LINK_MODEM_PIN_PWRKEY = 1,
    AUTOPILOT_LINK_MODEM_PIN_FLIGHT = 2,
    AUTOPILOT_LINK_MODEM_PIN_DTR = 3,
} autopilot_link_modem_pin_t;

typedef void (*autopilot_link_modem_pin_set_t)(autopilot_link_modem_pin_t pin, bool high, void *ctx);

/** `ms` is 1 to 5000. */
typedef void (*autopilot_link_modem_pwrkey_pulse_t)(uint16_t ms, void *ctx);

typedef void (*autopilot_link_modem_status_get_t)(void *ctx);

/** The link calls these in its RX task, only with values in range. They return quickly and never block. */
typedef struct {
    autopilot_link_modem_pin_set_t pin_set;
    autopilot_link_modem_pwrkey_pulse_t pwrkey_pulse;
    autopilot_link_modem_status_get_t status_get;
} autopilot_link_modem_handlers_t;

/** Safe to call twice. */
esp_err_t autopilot_link_modem_init(void);

/**
 * Call autopilot_link_modem_init first. The link copies the struct. Until the handlers are set, the link drops
 * PIN_SET and PWRKEY_PULSE, and answers STATUS_GET with the levels it holds.
 */
esp_err_t autopilot_link_modem_set_handlers(const autopilot_link_modem_handlers_t *handlers, void *ctx);

esp_err_t autopilot_link_modem_send_started(void);
