#pragma once

#include <stdbool.h>
#include "esp_err.h"

/** Handles LED_SET. Runs in the link's RX task: return quickly, never block. */
typedef void (*autopilot_link_led_handler_t)(bool on, void *ctx);

/** Safe to call twice. */
esp_err_t autopilot_link_led_init(void);

/** Call autopilot_link_led_init first. Until it is set, the link drops LED_SET. */
esp_err_t autopilot_link_led_set_handler(autopilot_link_led_handler_t handler, void *ctx);
