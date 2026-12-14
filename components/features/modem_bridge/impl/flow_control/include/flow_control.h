#pragma once

#include <stddef.h>
#include "esp_err.h"

/** Safe to call twice. */
esp_err_t flow_control_init(size_t capacity);

esp_err_t flow_control_update(size_t free_bytes);
