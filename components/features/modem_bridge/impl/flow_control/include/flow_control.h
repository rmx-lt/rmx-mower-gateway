#pragma once

#include <stddef.h>
#include "esp_err.h"

/** `capacity` is the size of the to-modem buffer in bytes, more than 4096. Safe to call twice. */
esp_err_t flow_control_init(size_t capacity);

/** Call it after each change of the free space. */
esp_err_t flow_control_update(size_t free_bytes);
