#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

/* Modem pin commands and the start notice (wiki Mower-Protocol §14.3, §14.5). F-REQ-003, F-REQ-004, F-REQ-010. */

/** The pins of PIN_SET, with their values on the link. */
typedef enum {
    AUTOPILOT_LINK_MODEM_PIN_PWRKEY = 1,
    AUTOPILOT_LINK_MODEM_PIN_FLIGHT = 2,
    AUTOPILOT_LINK_MODEM_PIN_DTR = 3,
} autopilot_link_modem_pin_t;

/** Handles PIN_SET. */
typedef void (*autopilot_link_modem_pin_set_t)(autopilot_link_modem_pin_t pin, bool high, void *ctx);

/** Handles PWRKEY_PULSE, 1 to 5000 ms. */
typedef void (*autopilot_link_modem_pwrkey_pulse_t)(uint16_t ms, void *ctx);

/** Handles STATUS_GET: read the pins and report them (autopilot_link_status.h). */
typedef void (*autopilot_link_modem_status_get_t)(void *ctx);

/**
 * The handlers of the modem commands. The link calls them in its RX task, only for a checked message with values
 * in range. They return quickly and never block.
 */
typedef struct {
    autopilot_link_modem_pin_set_t pin_set;
    autopilot_link_modem_pwrkey_pulse_t pwrkey_pulse;
    autopilot_link_modem_status_get_t status_get;
} autopilot_link_modem_handlers_t;

/** Open the bridge link and the control channel. Safe to call twice. */
esp_err_t autopilot_link_modem_init(void);

/** Set the handlers of the modem commands; the link copies the struct. Until they are set, the link drops the commands. */
esp_err_t autopilot_link_modem_set_handlers(const autopilot_link_modem_handlers_t *handlers, void *ctx);

/** Send STARTED: the gateway started and its buffers are empty (§14.5). */
esp_err_t autopilot_link_modem_send_started(void);
