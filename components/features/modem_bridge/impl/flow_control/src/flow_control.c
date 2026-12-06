/* flow_control.h over the pure thresholds and autopilot_link_flow.h. F-REQ-002. */
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "autopilot_link_flow.h"
#include "flow_control.h"
#include "flow_threshold.h"

static struct {
    StaticSemaphore_t lock_buf;
    SemaphoreHandle_t lock; /* held while PAUSE or RESUME is sent: two tasks call update, and the sends must keep their order */
    flow_threshold_t t;
    bool ready;
} s;

esp_err_t flow_control_init(size_t capacity)
{
    if (s.lock == NULL) {
        s.lock = xSemaphoreCreateMutexStatic(&s.lock_buf); /* shortcut: not safe if two tasks call init at once; main does it in order (DEC-010) */
    }
    xSemaphoreTake(s.lock, portMAX_DELAY);
    esp_err_t err = ESP_OK;
    if (!s.ready) {
        err = flow_threshold_init(&s.t, capacity) ? autopilot_link_flow_init() : ESP_ERR_INVALID_ARG;
        s.ready = err == ESP_OK;
    }
    xSemaphoreGive(s.lock);
    return err;
}

esp_err_t flow_control_update(size_t free_bytes)
{
    if (!s.ready) {
        return ESP_ERR_INVALID_STATE;
    }
    xSemaphoreTake(s.lock, portMAX_DELAY);
    flow_action_t a = flow_threshold_decide(&s.t, free_bytes);
    esp_err_t err = ESP_OK;
    if (a == FLOW_PAUSE) {
        err = autopilot_link_flow_send_pause();
    } else if (a == FLOW_RESUME) {
        err = autopilot_link_flow_send_resume();
    }
    if (err == ESP_OK) {
        flow_threshold_applied(&s.t, a); /* a failed send is decided again at the next update */
    }
    xSemaphoreGive(s.lock);
    return err;
}
