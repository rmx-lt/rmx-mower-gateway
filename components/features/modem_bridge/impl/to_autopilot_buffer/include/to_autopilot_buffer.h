#pragma once

#include <stdint.h>
#include "esp_err.h"

esp_err_t to_autopilot_buffer_start(uint32_t task_priority, uint32_t task_stack);
