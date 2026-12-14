#pragma once

#include "esp_err.h"

/** Safe to call twice. */
esp_err_t autopilot_link_flow_init(void);

esp_err_t autopilot_link_flow_send_pause(void);

esp_err_t autopilot_link_flow_send_resume(void);
