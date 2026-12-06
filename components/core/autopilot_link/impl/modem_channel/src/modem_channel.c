/*
 * autopilot_link_data_in.h and autopilot_link_data_out.h over framing.h: the modem channel, 0x01 (DEC-009, wiki
 * Mower-Protocol §14.2). The bytes go through unchanged and are never logged (NF-REQ-004). F-REQ-001, F-REQ-007.
 */
#include <stdbool.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "autopilot_link_data_in.h"
#include "autopilot_link_data_out.h"
#include "framing.h"

static struct {
    autopilot_link_data_in_receiver_t receiver;
    void *ctx;
} s;

static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;

/* Runs in the RX task of framing: the frame is checked. */
static void on_modem_frame(const uint8_t *payload, size_t len, void *ctx)
{
    (void)ctx;
    autopilot_link_data_in_receiver_t r;
    void *rctx;
    portENTER_CRITICAL(&s_lock);
    r = s.receiver;
    rctx = s.ctx;
    portEXIT_CRITICAL(&s_lock);
    if (r != NULL) {
        r(payload, len, rctx);
    } /* else dropped until the receiver is set */
}

esp_err_t autopilot_link_data_in_init(void)
{
    esp_err_t err = framing_open();
    return err == ESP_OK ? framing_ioctl_set_receiver(FRAMING_CHANNEL_MODEM, on_modem_frame, NULL) : err;
}

esp_err_t autopilot_link_data_in_set_receiver(autopilot_link_data_in_receiver_t receiver, void *ctx)
{
    portENTER_CRITICAL(&s_lock);
    s.receiver = receiver;
    s.ctx = ctx;
    portEXIT_CRITICAL(&s_lock);
    return ESP_OK;
}

esp_err_t autopilot_link_data_out_init(void)
{
    return framing_open();
}

esp_err_t autopilot_link_data_out_send(const uint8_t *data, size_t len, uint32_t timeout_ms, size_t *sent)
{
    if (sent == NULL || (data == NULL && len > 0)) {
        return ESP_ERR_INVALID_ARG;
    }
    *sent = 0;
    TickType_t start = xTaskGetTickCount();
    TickType_t budget = pdMS_TO_TICKS(timeout_ms);
    while (*sent < len) {
        size_t n = len - *sent;
        if (n > FRAMING_PAYLOAD_MAX) {
            n = FRAMING_PAYLOAD_MAX;
        }
        TickType_t used = xTaskGetTickCount() - start;
        uint32_t left_ms = used >= budget ? 0 : (uint32_t)((budget - used) * portTICK_PERIOD_MS);
        esp_err_t err = framing_write(FRAMING_CHANNEL_MODEM, data + *sent, n, left_ms);
        if (err != ESP_OK) {
            return err; /* ESP_ERR_TIMEOUT: *sent counts the bytes already queued */
        }
        *sent += n;
    }
    return ESP_OK;
}
