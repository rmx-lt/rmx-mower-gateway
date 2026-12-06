/*
 * modem_control.h: the modem pins on command (wiki Mower-Protocol §14.3), STATUS and STARTED (§14.5). The handlers
 * run in the link's RX task and only queue the command; the task modem_control does it, times the PWRKEY pulse and
 * polls the STATUS input. F-REQ-003, F-REQ-004, F-REQ-010, F-REQ-011.
 */
#include <stdbool.h>
#include "esp_err.h"
#include "esp_log.h"
#include "esp_task_wdt.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "autopilot_link_modem.h"
#include "autopilot_link_status.h"
#include "modem_control.h"
#include "modem_operation_driver.h"

#define QUEUE_COMMANDS 8
#define POLL_MS 10 /* STATUS is read this often; a change is reported within this time (F-REQ-004) */
/* The values of concurrency.yaml. */
#define TASK_PRIORITY 5
#define TASK_STACK 3072

#define MODEM_BITS (AUTOPILOT_LINK_STATUS_MODEM_STATUS | AUTOPILOT_LINK_STATUS_PWRKEY | \
                    AUTOPILOT_LINK_STATUS_FLIGHT | AUTOPILOT_LINK_STATUS_DTR)

static const char *TAG = "modem_control";

typedef enum { CMD_PIN_SET, CMD_PWRKEY_PULSE, CMD_STATUS_GET } cmd_type_t;

typedef struct {
    cmd_type_t type;
    autopilot_link_modem_pin_t pin;
    bool high;
    uint16_t ms;
} cmd_t;

static struct {
    bool started; /* shortcut: not safe if two tasks call init at once; main does it in order (DEC-010) */
    QueueHandle_t queue;
    bool status;      /* the STATUS input as last reported */
    bool pulsing;
    TickType_t pulse_start, pulse_ticks;
} s;

/* Read the pins and send STATUS with them (bits 0 to 3; the LED controller owns bit 4). */
static void report(void)
{
    modem_operation_driver_levels_t l;
    if (modem_operation_driver_read(&l) != ESP_OK) {
        return;
    }
    s.status = l.status;
    uint8_t levels = (l.status ? AUTOPILOT_LINK_STATUS_MODEM_STATUS : 0) | (l.pwrkey ? AUTOPILOT_LINK_STATUS_PWRKEY : 0) |
                     (l.flight ? AUTOPILOT_LINK_STATUS_FLIGHT : 0) | (l.dtr ? AUTOPILOT_LINK_STATUS_DTR : 0);
    autopilot_link_status_report(MODEM_BITS, levels); /* a lost STATUS is corrected by the next STATUS_GET */
}

static void do_command(const cmd_t *c)
{
    switch (c->type) {
    case CMD_PIN_SET:
        if (c->pin == AUTOPILOT_LINK_MODEM_PIN_PWRKEY && s.pulsing) {
            return; /* dropped during a pulse (§14.3) */
        }
        modem_operation_driver_write(c->pin == AUTOPILOT_LINK_MODEM_PIN_PWRKEY   ? MODEM_OPERATION_DRIVER_PIN_PWRKEY
                                     : c->pin == AUTOPILOT_LINK_MODEM_PIN_FLIGHT ? MODEM_OPERATION_DRIVER_PIN_FLIGHT
                                                                                 : MODEM_OPERATION_DRIVER_PIN_DTR,
                                     c->high);
        report();
        break;
    case CMD_PWRKEY_PULSE:
        if (s.pulsing) {
            return; /* dropped during a pulse (§14.3) */
        }
        if (modem_operation_driver_write(MODEM_OPERATION_DRIVER_PIN_PWRKEY, true) == ESP_OK) {
            s.pulsing = true;
            s.pulse_start = xTaskGetTickCount();
            s.pulse_ticks = pdMS_TO_TICKS(c->ms);
        } /* STATUS goes out at the end of the pulse (§14.3) */
        break;
    case CMD_STATUS_GET:
        report();
        break;
    }
}

static void modem_control_task(void *arg)
{
    (void)arg;
    esp_task_wdt_add(NULL);
    modem_operation_driver_levels_t l = {0};
    s.status = modem_operation_driver_read(&l) == ESP_OK && l.status;
    ESP_LOGI(TAG, "pins: PWRKEY %d, FLIGHT %d, DTR %d; STATUS %d", l.pwrkey, l.flight, l.dtr, l.status);
    for (;;) {
        esp_task_wdt_reset();
        TickType_t wait = pdMS_TO_TICKS(POLL_MS);
        if (s.pulsing) {
            TickType_t gone = xTaskGetTickCount() - s.pulse_start;
            TickType_t left = gone >= s.pulse_ticks ? 0 : s.pulse_ticks - gone;
            wait = left < wait ? left : wait;
        }
        cmd_t c;
        bool got = xQueueReceive(s.queue, &c, wait) == pdTRUE;
        if (s.pulsing && xTaskGetTickCount() - s.pulse_start >= s.pulse_ticks) {
            modem_operation_driver_write(MODEM_OPERATION_DRIVER_PIN_PWRKEY, false);
            s.pulsing = false;
            report();
        }
        if (got) {
            do_command(&c);
        }
        if (modem_operation_driver_read(&l) == ESP_OK && l.status != s.status) {
            report(); /* F-REQ-004 */
        }
    }
}

/* The handlers run in the link's RX task: queue and return. A full queue drops the command. */
static void queue_command(const cmd_t *c)
{
    xQueueSend(s.queue, c, 0);
}

static void on_pin_set(autopilot_link_modem_pin_t pin, bool high, void *ctx)
{
    (void)ctx;
    queue_command(&(cmd_t){.type = CMD_PIN_SET, .pin = pin, .high = high});
}

static void on_pwrkey_pulse(uint16_t ms, void *ctx)
{
    (void)ctx;
    queue_command(&(cmd_t){.type = CMD_PWRKEY_PULSE, .ms = ms});
}

static void on_status_get(void *ctx)
{
    (void)ctx;
    queue_command(&(cmd_t){.type = CMD_STATUS_GET});
}

esp_err_t modem_control_init(void)
{
    if (s.started) {
        return ESP_OK;
    }
    esp_err_t err = modem_operation_driver_open(); /* first: the safe state (F-REQ-011, DEC-010) */
    if (err == ESP_OK) {
        err = autopilot_link_modem_init();
    }
    if (err == ESP_OK) {
        err = autopilot_link_status_init();
    }
    if (err != ESP_OK) {
        return err;
    }
    s.queue = xQueueCreate(QUEUE_COMMANDS, sizeof(cmd_t));
    if (s.queue == NULL ||
        xTaskCreate(modem_control_task, "modem_control", TASK_STACK, NULL, TASK_PRIORITY, NULL) != pdPASS) {
        return ESP_ERR_NO_MEM; /* shortcut: a failed start leaves its queue behind: no close, no recovery owner yet */
    }
    const autopilot_link_modem_handlers_t h = {
        .pin_set = on_pin_set, .pwrkey_pulse = on_pwrkey_pulse, .status_get = on_status_get};
    err = autopilot_link_modem_set_handlers(&h, NULL);
    s.started = err == ESP_OK;
    return err;
}

esp_err_t modem_control_send_started(void)
{
    return autopilot_link_modem_send_started();
}
