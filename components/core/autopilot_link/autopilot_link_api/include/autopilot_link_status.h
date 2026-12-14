#pragma once

#include <stdint.h>
#include "esp_err.h"

/* The STATUS message and the levels it holds (wiki Mower-Protocol §14.3). */

#define AUTOPILOT_LINK_STATUS_MODEM_STATUS (1u << 0) /**< STATUS input from the modem, 1 = modem on */
#define AUTOPILOT_LINK_STATUS_PWRKEY (1u << 1)
#define AUTOPILOT_LINK_STATUS_FLIGHT (1u << 2)
#define AUTOPILOT_LINK_STATUS_DTR (1u << 3)
#define AUTOPILOT_LINK_STATUS_LED (1u << 4)

/** Take the control channel; it sends after autopilot_link_init. Safe to call twice. All levels start at 0. */
esp_err_t autopilot_link_status_init(void);

/** Set the bits under `mask` to those of `levels` in the STATUS byte the link holds, then send STATUS. */
esp_err_t autopilot_link_status_report(uint8_t mask, uint8_t levels);
