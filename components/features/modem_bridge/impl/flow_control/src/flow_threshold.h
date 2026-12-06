#pragma once

/* Pure flow thresholds (wiki Mower-Protocol §14.4, DEC-008). No ESP-IDF header.
 * PAUSE when 2048 bytes or fewer are free, RESUME when the buffer is half empty again, nothing in between. */

#include <stdbool.h>
#include <stddef.h>

#define FLOW_PAUSE_FREE 2048

typedef enum { FLOW_NONE, FLOW_PAUSE, FLOW_RESUME } flow_action_t;

typedef struct {
    size_t capacity;
    bool paused; /* what the autopilot was last told; it starts not paused */
} flow_threshold_t;

/** Set the buffer size. False (and no change) unless `capacity` is more than 2 * FLOW_PAUSE_FREE, so the thresholds do not overlap. */
bool flow_threshold_init(flow_threshold_t *t, size_t capacity);

/** What to send for `free_bytes` of free space. Does not change `t`. */
flow_action_t flow_threshold_decide(const flow_threshold_t *t, size_t free_bytes);

/** Record that `action` was sent. Call it only after the send worked, so a failed send is decided again. */
void flow_threshold_applied(flow_threshold_t *t, flow_action_t action);
