#pragma once

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

/** Receives the payload of one checked modem frame, in order. Runs in the link's RX task: copy and return, never block.
 *  `data` is valid only until the receiver returns. */
typedef void (*autopilot_link_data_in_receiver_t)(const uint8_t *data, size_t len, void *ctx);

/** Safe to call twice. */
esp_err_t autopilot_link_data_in_init(void);

/** Until it is set, the link drops the modem bytes. */
esp_err_t autopilot_link_data_in_set_receiver(autopilot_link_data_in_receiver_t receiver, void *ctx);
