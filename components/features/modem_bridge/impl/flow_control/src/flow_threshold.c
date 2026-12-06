#include "flow_threshold.h"

bool flow_threshold_init(flow_threshold_t *t, size_t capacity)
{
    if (t == NULL || capacity <= 2 * FLOW_PAUSE_FREE) {
        return false;
    }
    t->capacity = capacity;
    t->paused = false;
    return true;
}

flow_action_t flow_threshold_decide(const flow_threshold_t *t, size_t free_bytes)
{
    if (!t->paused && free_bytes <= FLOW_PAUSE_FREE) {
        return FLOW_PAUSE;
    }
    if (t->paused && free_bytes >= t->capacity / 2) {
        return FLOW_RESUME;
    }
    return FLOW_NONE;
}

void flow_threshold_applied(flow_threshold_t *t, flow_action_t action)
{
    if (action == FLOW_PAUSE) {
        t->paused = true;
    } else if (action == FLOW_RESUME) {
        t->paused = false;
    }
}
