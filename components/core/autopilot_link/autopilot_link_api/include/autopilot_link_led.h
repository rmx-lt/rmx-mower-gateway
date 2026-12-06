#pragma once

#include <stdbool.h>
#include "esp_err.h"

/* LED commands (wiki Mower-Protocol §14.3). F-REQ-005. */

/** Handles LED_SET. Runs in the link's RX task: return quickly, never block. */
typedef void (*autopilot_link_led_handler_t)(bool on, void *ctx);

/** Open the bridge link and the control channel. Safe to call twice. */
esp_err_t autopilot_link_led_init(void);

/** Set the handler of LED_SET. Until it is set, the link drops LED_SET. */
esp_err_t autopilot_link_led_set_handler(autopilot_link_led_handler_t handler, void *ctx);
