#include <string.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "autopilot_link_flow.h"
#include "autopilot_link_led.h"
#include "autopilot_link_modem.h"
#include "autopilot_link_status.h"
#include "control_message.h"
#include "firmware_version.h"
#include "framing.h"

_Static_assert(AUTOPILOT_LINK_MODEM_PIN_PWRKEY == 1 && AUTOPILOT_LINK_MODEM_PIN_FLIGHT == 2 && AUTOPILOT_LINK_MODEM_PIN_DTR == 3,
               "control_message_decode accepts the pins 1 to 3");
_Static_assert(sizeof FIRMWARE_VERSION_TEXT - 1 <= CONTROL_VERSION_TEXT_MAX, "VERSION holds the text");

/* Short: the link's RX task also sends (PAUSE, STATUS), and while it waits it reads no frame. */
#define SEND_TIMEOUT_MS 10

static struct {
    StaticSemaphore_t lock_buf;
    SemaphoreHandle_t lock; /* held while STATUS is sent: two tasks report, and the frames must keep their order */
    uint8_t status;
    autopilot_link_modem_handlers_t modem;
    void *modem_ctx;
    autopilot_link_led_handler_t led;
    void *led_ctx;
} s;

static esp_err_t send(const uint8_t *msg, size_t len)
{
    return framing_write(FRAMING_CHANNEL_CONTROL, msg, len, SEND_TIMEOUT_MS);
}

static void on_control_frame(const uint8_t *payload, size_t len, void *ctx)
{
    (void)ctx;
    control_msg_t m;
    if (!control_message_decode(payload, len, &m)) {
        return;
    }
    xSemaphoreTake(s.lock, portMAX_DELAY);
    autopilot_link_modem_handlers_t modem = s.modem;
    void *modem_ctx = s.modem_ctx;
    autopilot_link_led_handler_t led = s.led;
    void *led_ctx = s.led_ctx;
    uint8_t status = s.status;
    xSemaphoreGive(s.lock);

    switch (m.type) {
    case CONTROL_MSG_STATUS_GET:
        if (modem.status_get != NULL) {
            modem.status_get(modem_ctx);
        } else {
            uint8_t out[CONTROL_MESSAGE_MAX];
            send(out, control_message_encode_status(status, out));
        }
        break;
    case CONTROL_MSG_PIN_SET:
        if (modem.pin_set != NULL) {
            modem.pin_set((autopilot_link_modem_pin_t)m.pin, m.high, modem_ctx);
        }
        break;
    case CONTROL_MSG_PWRKEY_PULSE:
        if (modem.pwrkey_pulse != NULL) {
            modem.pwrkey_pulse(m.ms, modem_ctx);
        }
        break;
    case CONTROL_MSG_LED_SET:
        if (led != NULL) {
            led(m.high, led_ctx);
        }
        break;
    case CONTROL_MSG_VERSION_GET: {
        uint8_t out[CONTROL_VERSION_MESSAGE_MAX];
        send(out, control_message_encode_version(FIRMWARE_VERSION_TEXT, out));
        break;
    }
    default:
        break;
    }
}

static esp_err_t take_channel(void)
{
    if (s.lock == NULL) {
        s.lock = xSemaphoreCreateMutexStatic(&s.lock_buf);
    }
    return framing_ioctl_set_receiver(FRAMING_CHANNEL_CONTROL, on_control_frame, NULL);
}

esp_err_t autopilot_link_flow_init(void)
{
    return take_channel();
}

esp_err_t autopilot_link_flow_send_pause(void)
{
    uint8_t out[CONTROL_MESSAGE_MAX];
    return send(out, control_message_encode_pause(out));
}

esp_err_t autopilot_link_flow_send_resume(void)
{
    uint8_t out[CONTROL_MESSAGE_MAX];
    return send(out, control_message_encode_resume(out));
}

esp_err_t autopilot_link_modem_init(void)
{
    return take_channel();
}

esp_err_t autopilot_link_modem_set_handlers(const autopilot_link_modem_handlers_t *handlers, void *ctx)
{
    if (handlers == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (s.lock == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    xSemaphoreTake(s.lock, portMAX_DELAY);
    s.modem = *handlers;
    s.modem_ctx = ctx;
    xSemaphoreGive(s.lock);
    return ESP_OK;
}

esp_err_t autopilot_link_modem_send_started(void)
{
    uint8_t out[CONTROL_MESSAGE_MAX];
    return send(out, control_message_encode_started(out));
}

esp_err_t autopilot_link_led_init(void)
{
    return take_channel();
}

esp_err_t autopilot_link_led_set_handler(autopilot_link_led_handler_t handler, void *ctx)
{
    if (s.lock == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    xSemaphoreTake(s.lock, portMAX_DELAY);
    s.led = handler;
    s.led_ctx = ctx;
    xSemaphoreGive(s.lock);
    return ESP_OK;
}

esp_err_t autopilot_link_status_init(void)
{
    return take_channel();
}

esp_err_t autopilot_link_status_report(uint8_t mask, uint8_t levels)
{
    uint8_t out[CONTROL_MESSAGE_MAX];
    if (s.lock == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    xSemaphoreTake(s.lock, portMAX_DELAY);
    s.status = (uint8_t)((s.status & ~mask) | (levels & mask));
    esp_err_t err = send(out, control_message_encode_status(s.status, out));
    xSemaphoreGive(s.lock);
    return err;
}
