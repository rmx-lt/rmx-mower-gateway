/*
 * The control channel of the bridge link: the four api headers of the autopilot link that carry control messages
 *, over framing.h and the pure control_message codec.
 */
#include <string.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "autopilot_link_flow.h"
#include "autopilot_link_led.h"
#include "autopilot_link_modem.h"
#include "autopilot_link_status.h"
#include "control_message.h"
#include "framing.h"

/* The pure codec has no ESP-IDF header, so it repeats these values: the build fails if the copies drift. */
_Static_assert(AUTOPILOT_LINK_MODEM_PIN_PWRKEY == 1 && AUTOPILOT_LINK_MODEM_PIN_FLIGHT == 2 && AUTOPILOT_LINK_MODEM_PIN_DTR == 3,
               "control_message_decode accepts the pins 1 to 3");

/* A control frame waits at most this long for queue space. The RX task also sends (on STATUS_GET), so it is short. */
#define SEND_TIMEOUT_MS 10

static struct {
    StaticSemaphore_t lock_buf;
    SemaphoreHandle_t lock; /* guards everything below; held while STATUS is sent, so STATUS frames keep their order */
    bool opened;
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

/* Runs in the RX task of framing: the frame is checked, the message is not yet. */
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
    default:
        break; /* decode returns only the four types above */
    }
}

/* Open framing and take the control channel. The same for the four init functions: safe to call twice. */
static esp_err_t open_link(void)
{
    if (s.lock == NULL) {
        s.lock = xSemaphoreCreateMutexStatic(&s.lock_buf); /* shortcut: not safe if two tasks call init at once; main does it in order */
    }
    xSemaphoreTake(s.lock, portMAX_DELAY);
    esp_err_t err = ESP_OK;
    if (!s.opened) {
        err = framing_open();
        if (err == ESP_OK) {
            err = framing_ioctl_set_receiver(FRAMING_CHANNEL_CONTROL, on_control_frame, NULL);
        }
        s.opened = err == ESP_OK;
    }
    xSemaphoreGive(s.lock);
    return err;
}

esp_err_t autopilot_link_flow_init(void)
{
    return open_link();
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
    return open_link();
}

esp_err_t autopilot_link_modem_set_handlers(const autopilot_link_modem_handlers_t *handlers, void *ctx)
{
    if (handlers == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (s.lock == NULL) {
        return ESP_ERR_INVALID_STATE; /* call the _init of this header first */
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
    return open_link();
}

esp_err_t autopilot_link_led_set_handler(autopilot_link_led_handler_t handler, void *ctx)
{
    if (s.lock == NULL) {
        return ESP_ERR_INVALID_STATE; /* call the _init of this header first */
    }
    xSemaphoreTake(s.lock, portMAX_DELAY);
    s.led = handler;
    s.led_ctx = ctx;
    xSemaphoreGive(s.lock);
    return ESP_OK;
}

esp_err_t autopilot_link_status_init(void)
{
    return open_link();
}

esp_err_t autopilot_link_status_report(uint8_t mask, uint8_t levels)
{
    uint8_t out[CONTROL_MESSAGE_MAX];
    if (s.lock == NULL) {
        return ESP_ERR_INVALID_STATE; /* call the _init of this header first */
    }
    xSemaphoreTake(s.lock, portMAX_DELAY);
    s.status = (uint8_t)((s.status & ~mask) | (levels & mask));
    esp_err_t err = send(out, control_message_encode_status(s.status, out));
    xSemaphoreGive(s.lock);
    return err;
}
