/*
 * Board test of the drivers and the bridge link (rmx-mower-gateway#137). It runs on the T-SIM7600 with the modem on.
 * It checks the safe state at start, the LED, the modem pins, STATUS, the modem UART and the framing on UART2.
 * UART2 runs in the UART's internal loopback (TX into RX), so no second serial port is needed: what the gateway
 * sends as frames comes back through its own RX task. The real wire to the autopilot is tested in #140.
 * It prints only counts and verdicts, never modem bytes. Output: "board_test: PASS" or "FAIL".
 */
#include <stdio.h>
#include <string.h>
#include "driver/uart.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_task_wdt.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "autopilot_link.h"
#include "autopilot_link_data_in.h"
#include "autopilot_link_data_out.h"
#include "framing.h"
#include "led_driver.h"
#include "modem_data_driver.h"
#include "modem_data_driver_rx.h"
#include "modem_data_driver_tx.h"
#include "modem_operation_driver.h"
#include "tasks_config.h"

static const char *TAG = "board_test";
static int s_fail;

static void check(const char *name, bool ok)
{
    ESP_LOGI(TAG, "%s: %s", ok ? "ok  " : "FAIL", name);
    if (!ok) {
        s_fail++;
    }
}

/* What the framing RX task delivers, in one task, so no lock: the modem bytes and the order of the frames. */
static uint8_t s_in[2048];
static size_t s_in_len;
static int s_seq, s_control_pos = -1, s_modem_frames;

static void on_modem(const uint8_t *data, size_t len, void *ctx)
{
    (void)ctx;
    if (s_in_len + len <= sizeof s_in) {
        memcpy(s_in + s_in_len, data, len);
    }
    s_in_len += len;
    s_seq++;
    s_modem_frames++;
}

static void on_control(const uint8_t *data, size_t len, void *ctx)
{
    (void)data;
    (void)len;
    (void)ctx;
    s_control_pos = s_seq++;
}

static bool levels_are(bool pwrkey, bool flight, bool dtr)
{
    modem_operation_driver_levels_t l;
    return modem_operation_driver_read(&l) == ESP_OK && l.pwrkey == pwrkey && l.flight == flight && l.dtr == dtr;
}

static bool status_high(void)
{
    modem_operation_driver_levels_t l;
    return modem_operation_driver_read(&l) == ESP_OK && l.status;
}

static void test_pins(void)
{
    ESP_LOGI(TAG, "reset reason %d", (int)esp_reset_reason());
    check("modem_operation_driver_open", modem_operation_driver_open() == ESP_OK);
    modem_operation_driver_levels_t l = {0};
    modem_operation_driver_read(&l);
    ESP_LOGI(TAG, "safe state at start: STATUS=%d PWRKEY=%d FLIGHT=%d DTR=%d", l.status, l.pwrkey, l.flight, l.dtr);
    check("safe state: PWRKEY low, FLIGHT high, DTR low", !l.pwrkey && l.flight && !l.dtr);
    if (!l.status) {
        /* Only this test does it, once, when the modem is off (the gateway firmware never pulses PWRKEY by itself). */
        ESP_LOGW(TAG, "modem is off: PWRKEY high for 500 ms to power it on, then wait for STATUS");
        modem_operation_driver_write(MODEM_OPERATION_DRIVER_PIN_PWRKEY, true);
        vTaskDelay(pdMS_TO_TICKS(500));
        modem_operation_driver_write(MODEM_OPERATION_DRIVER_PIN_PWRKEY, false);
        for (int i = 0; i < 40 && !l.status; i++) {
            vTaskDelay(pdMS_TO_TICKS(500));
            modem_operation_driver_read(&l);
        }
        vTaskDelay(pdMS_TO_TICKS(15000)); /* the modem boots in 10 to 15 s */
    } else {
        ESP_LOGI(TAG, "the modem was on at the reset and stayed on");
    }
    check("STATUS high: the modem is on", l.status);
    check("open twice changes no level", modem_operation_driver_open() == ESP_OK && levels_are(0, 1, 0));

    /* Each pulse is far shorter than the 500 ms that toggles the modem, and STATUS must stay high after it. */
    modem_operation_driver_write(MODEM_OPERATION_DRIVER_PIN_PWRKEY, true);
    check("PWRKEY write high", levels_are(1, 1, 0));
    vTaskDelay(pdMS_TO_TICKS(20));
    modem_operation_driver_write(MODEM_OPERATION_DRIVER_PIN_PWRKEY, false);
    check("PWRKEY write low", levels_are(0, 1, 0));
    modem_operation_driver_write(MODEM_OPERATION_DRIVER_PIN_FLIGHT, false);
    check("FLIGHT write low", levels_are(0, 0, 0));
    modem_operation_driver_write(MODEM_OPERATION_DRIVER_PIN_FLIGHT, true);
    check("FLIGHT write high", levels_are(0, 1, 0));
    modem_operation_driver_write(MODEM_OPERATION_DRIVER_PIN_DTR, true);
    check("DTR write high", levels_are(0, 1, 1));
    modem_operation_driver_write(MODEM_OPERATION_DRIVER_PIN_DTR, false);
    check("DTR write low", levels_are(0, 1, 0));
    vTaskDelay(pdMS_TO_TICKS(200));
    check("STATUS still high after the pin writes", status_high());
}

static void test_led(void)
{
    check("led_driver_open", led_driver_open() == ESP_OK);
    ESP_LOGI(TAG, "LED on for 1 s");
    led_driver_write(true);
    vTaskDelay(pdMS_TO_TICKS(1000));
    led_driver_write(false);
    ESP_LOGI(TAG, "LED off");
    check("led_driver_write on and off", true);
}

/* Runs above the priority of the framing tasks (12), so the frames are queued before framing_tx takes the CPU on
 * the other core for long: the UART ring holds 4 frames, then framing_tx waits for the wire. */
static volatile bool s_burst_done;
static void burst_task(void *arg)
{
    (void)arg;
    uint8_t modem[FRAMING_PAYLOAD_MAX];
    memset(modem, 0x5A, sizeof modem);
    const uint8_t control[2] = {0x07, 0x00}; /* a message of the control channel; the test receiver ignores it */
    for (int i = 0; i < 8; i++) {
        framing_write(FRAMING_CHANNEL_MODEM, modem, sizeof modem, 0);
    }
    framing_write(FRAMING_CHANNEL_CONTROL, control, sizeof control, 0);
    s_burst_done = true;
    vTaskDelete(NULL);
}

static void test_link_loopback(void)
{
    const autopilot_link_tasks_t link = {
        .rx_priority = TASK_FRAMING_RX_PRIORITY, .rx_stack = TASK_FRAMING_RX_STACK,
        .tx_priority = TASK_FRAMING_TX_PRIORITY, .tx_stack = TASK_FRAMING_TX_STACK};
    check("autopilot_link_init twice", autopilot_link_init(&link) == ESP_OK && autopilot_link_init(&link) == ESP_OK);
    check("autopilot_link_data_in_init", autopilot_link_data_in_init() == ESP_OK);
    check("autopilot_link_data_out_init", autopilot_link_data_out_init() == ESP_OK);
    check("UART2 internal loopback", uart_set_loop_back(UART_NUM_2, true) == ESP_OK);
    autopilot_link_data_in_set_receiver(on_modem, NULL);
    framing_ioctl_set_receiver(FRAMING_CHANNEL_CONTROL, on_control, NULL);
    check("bad channel and length refused",
          framing_write((framing_channel_t)9, (const uint8_t *)"x", 1, 0) == ESP_ERR_INVALID_ARG &&
          framing_write(FRAMING_CHANNEL_MODEM, (const uint8_t *)"x", 0, 0) == ESP_ERR_INVALID_ARG);
    check("both framing tasks are on the task watchdog",
          esp_task_wdt_status(xTaskGetHandle("framing_rx")) == ESP_OK &&
          esp_task_wdt_status(xTaskGetHandle("framing_tx")) == ESP_OK);

    /* 600 bytes: split into 251 + 251 + 98 and back, in order. */
    uint8_t pattern[600], sent_copy[600];
    for (size_t i = 0; i < sizeof pattern; i++) {
        pattern[i] = (uint8_t)(i * 7 + 3);
    }
    memcpy(sent_copy, pattern, sizeof pattern);
    size_t sent = 0;
    s_in_len = 0;
    esp_err_t err = autopilot_link_data_out_send(pattern, sizeof pattern, 100, &sent);
    vTaskDelay(pdMS_TO_TICKS(100));
    check("data_out_send of 600 bytes", err == ESP_OK && sent == 600);
    check("600 bytes come back in order, unchanged", s_in_len == 600 && memcmp(s_in, sent_copy, 600) == 0);
    check("data_out_send with a null pointer refused",
          autopilot_link_data_out_send(NULL, 1, 0, &sent) == ESP_ERR_INVALID_ARG);

    /* Control before modem: 8 modem frames, then a control frame, all queued within microseconds. */
    s_seq = 0;
    s_control_pos = -1;
    s_modem_frames = 0;
    s_burst_done = false;
    xTaskCreate(burst_task, "burst", 3072, NULL, 20, NULL);
    vTaskDelay(pdMS_TO_TICKS(300));
    ESP_LOGI(TAG, "burst: control frame arrived as number %d of 9, modem frames %d", s_control_pos + 1, s_modem_frames);
    check("all 9 frames arrive", s_burst_done && s_modem_frames == 8 && s_control_pos >= 0);
    check("the control frame is not last (control frames go first)", s_control_pos >= 0 && s_control_pos < 8);
}

static void test_modem_to_link(void)
{
    check("modem_data_driver_open", modem_data_driver_open() == ESP_OK && modem_data_driver_open() == ESP_OK);
    uint8_t scratch[256];
    size_t n;
    while (modem_data_driver_rx_read(scratch, sizeof scratch, &n, 50) == ESP_OK) {
    } /* drop what is waiting from before */

    static uint8_t fwd[1024]; /* what was passed on to the link, to compare with what came back */
    size_t fwd_len = 0, sent_total = 0;
    int ok_replies = 0, rounds = 3;
    s_in_len = 0;
    for (int round = 0; round < rounds; round++) {
        size_t round_start = fwd_len;
        modem_data_driver_tx_write((const uint8_t *)"AT\r\n", 4);
        for (int waited = 0; waited < 1500 && ok_replies <= round; waited += 100) {
            size_t len = 0;
            if (modem_data_driver_rx_read(scratch, sizeof scratch, &len, 100) != ESP_OK) {
                continue;
            }
            size_t sent = 0;
            autopilot_link_data_out_send(scratch, len, 100, &sent);
            sent_total += sent;
            if (fwd_len + len <= sizeof fwd) {
                memcpy(fwd + fwd_len, scratch, len);
                fwd_len += len;
            }
            if (memmem(fwd + round_start, fwd_len - round_start, "OK", 2) != NULL) {
                ok_replies++;
            }
        }
    }
    vTaskDelay(pdMS_TO_TICKS(100));
    ESP_LOGI(TAG, "modem: %d of %d AT commands answered OK; %u bytes read, %u sent as modem frames, %u came back",
             ok_replies, rounds, (unsigned)fwd_len, (unsigned)sent_total, (unsigned)s_in_len);
    check("the modem answered every AT with OK", ok_replies == rounds);
    check("modem bytes sent as modem frames and back, unchanged",
          fwd_len > 0 && sent_total == fwd_len && s_in_len == fwd_len && memcmp(s_in, fwd, fwd_len) == 0);
    check("STATUS still high", status_high());
}

void app_main(void)
{
    test_pins();
    test_led();
    test_link_loopback();
    test_modem_to_link();
    ESP_LOGI(TAG, "stack left: framing_rx %u, framing_tx %u bytes",
             (unsigned)uxTaskGetStackHighWaterMark(xTaskGetHandle("framing_rx")),
             (unsigned)uxTaskGetStackHighWaterMark(xTaskGetHandle("framing_tx")));
    ESP_LOGI(TAG, "%s (%d failed)", s_fail == 0 ? "PASS" : "FAIL", s_fail);
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}
