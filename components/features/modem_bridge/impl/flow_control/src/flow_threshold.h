#pragma once

#include <stdbool.h>
#include <stddef.h>

#define FLOW_PAUSE_FREE 2048

typedef enum { FLOW_NONE, FLOW_PAUSE, FLOW_RESUME } flow_action_t;

typedef struct {
    size_t capacity;
    bool paused;
} flow_threshold_t;

bool flow_threshold_init(flow_threshold_t *t, size_t capacity);

flow_action_t flow_threshold_decide(const flow_threshold_t *t, size_t free_bytes);

void flow_threshold_applied(flow_threshold_t *t, flow_action_t action);
