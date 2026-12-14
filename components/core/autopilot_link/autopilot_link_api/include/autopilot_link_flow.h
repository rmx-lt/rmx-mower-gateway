#pragma once

#include "esp_err.h"

/* Flow control of the modem bytes from the autopilot (wiki Mower-Protocol §14.4). */

/** Take the control channel; it sends after autopilot_link_init. Safe to call twice. */
esp_err_t autopilot_link_flow_init(void);

/** Send PAUSE: the autopilot sends no modem frame until RESUME. */
esp_err_t autopilot_link_flow_send_pause(void);

/** Send RESUME. */
esp_err_t autopilot_link_flow_send_resume(void);
