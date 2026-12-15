#pragma once

#include <stdint.h>
#include "esp_err.h"

#define AUTOPILOT_LINK_STATUS_MODEM_STATUS (1u << 0) /**< 1 = modem on */
#define AUTOPILOT_LINK_STATUS_PWRKEY (1u << 1)
#define AUTOPILOT_LINK_STATUS_FLIGHT (1u << 2)
#define AUTOPILOT_LINK_STATUS_DTR (1u << 3)
#define AUTOPILOT_LINK_STATUS_LED (1u << 4)

/** Safe to call twice. All levels start at 0. */
esp_err_t autopilot_link_status_init(void);

/**
 * Set the bits under `mask` to those of `levels` in the STATUS byte the link holds, then send STATUS.
 * Call autopilot_link_status_init first.
 */
esp_err_t autopilot_link_status_report(uint8_t mask, uint8_t levels);
