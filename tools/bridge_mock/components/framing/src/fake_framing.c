/*
 * Fake framing.h for the board check (rmx-mower-gateway#140). No UART and no task: framing_write puts the frame in a
 * queue of its channel (8 frames, as the real one), and the mocked autopilot takes it from there. The mock calls the
 * receivers itself, in its own task, as framing_rx does. The order of control before modem frames is not modelled:
 * the real framing has it, checked in its board test (#137).
 */
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "autopilot_link.h"
#include "fake_framing.h"

#define QUEUE_FRAMES 8

static struct {
    bool opened;
    QueueHandle_t queue[3]; /* by channel value; 0 is unused */
    framing_receiver_t receiver[3];
    void *receiver_ctx[3];
} s;

static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;

static bool channel_ok(framing_channel_t channel)
{
    return channel == FRAMING_CHANNEL_MODEM || channel == FRAMING_CHANNEL_CONTROL;
}

esp_err_t autopilot_link_init(const autopilot_link_tasks_t *tasks)
{
    (void)tasks; /* no task here: the mock calls the receivers itself */
    if (s.opened) {
        return ESP_OK;
    }
    s.queue[FRAMING_CHANNEL_MODEM] = xQueueCreate(QUEUE_FRAMES, sizeof(fake_frame_t));
    s.queue[FRAMING_CHANNEL_CONTROL] = xQueueCreate(QUEUE_FRAMES, sizeof(fake_frame_t));
    if (s.queue[FRAMING_CHANNEL_MODEM] == NULL || s.queue[FRAMING_CHANNEL_CONTROL] == NULL) {
        return ESP_ERR_NO_MEM;
    }
    s.opened = true;
    return ESP_OK;
}

esp_err_t framing_write(framing_channel_t channel, const uint8_t *payload, size_t len, uint32_t timeout_ms)
{
    if (!channel_ok(channel) || payload == NULL || len < 1 || len > FRAMING_PAYLOAD_MAX) {
        return ESP_ERR_INVALID_ARG;
    }
    if (!s.opened) {
        return ESP_ERR_INVALID_STATE;
    }
    fake_frame_t f = {.len = (uint8_t)len};
    memcpy(f.data, payload, len);
    return xQueueSend(s.queue[channel], &f, pdMS_TO_TICKS(timeout_ms)) == pdTRUE ? ESP_OK : ESP_ERR_TIMEOUT;
}

esp_err_t framing_ioctl_set_receiver(framing_channel_t channel, framing_receiver_t receiver, void *ctx)
{
    if (!channel_ok(channel)) {
        return ESP_ERR_INVALID_ARG;
    }
    portENTER_CRITICAL(&s_lock);
    s.receiver[channel] = receiver;
    s.receiver_ctx[channel] = ctx;
    portEXIT_CRITICAL(&s_lock);
    return ESP_OK;
}

bool fake_framing_take(framing_channel_t channel, fake_frame_t *out, uint32_t timeout_ms)
{
    return channel_ok(channel) && s.opened && xQueueReceive(s.queue[channel], out, pdMS_TO_TICKS(timeout_ms)) == pdTRUE;
}

void fake_framing_deliver(framing_channel_t channel, const uint8_t *payload, size_t len)
{
    if (!channel_ok(channel) || len < 1 || len > FRAMING_PAYLOAD_MAX) {
        return; /* the real framing drops such a frame */
    }
    portENTER_CRITICAL(&s_lock);
    framing_receiver_t r = s.receiver[channel];
    void *ctx = s.receiver_ctx[channel];
    portEXIT_CRITICAL(&s_lock);
    if (r != NULL) {
        r(payload, len, ctx);
    }
}
