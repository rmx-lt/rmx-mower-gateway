#pragma once

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

/* Modem bytes from the autopilot on the modem channel (wiki Mower-Protocol §14.2). F-REQ-001, F-REQ-007. */

/** Receives the payload of one checked modem frame, in order. Runs in the link's RX task: copy and return, never block. */
typedef void (*autopilot_link_data_in_receiver_t)(const uint8_t *data, size_t len, void *ctx);

/** Open the bridge link and the modem channel. Safe to call twice. */
esp_err_t autopilot_link_data_in_init(void);

/** Set the one receiver of the modem bytes. Until it is set, the link drops them. */
esp_err_t autopilot_link_data_in_set_receiver(autopilot_link_data_in_receiver_t receiver, void *ctx);
