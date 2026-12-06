/*
 * to_autopilot_buffer.h: the task to_autopilot reads UART1 and sends the bytes on the modem channel. The modem cannot
 * be paused (§14.4): the bytes wait in the UART's RX ring (4096 bytes) and in `chunk` until the link takes them, and
 * none is dropped here. The bytes go through unchanged and are never logged (NF-REQ-004).
 * F-REQ-001, F-REQ-002, NF-REQ-002, NF-REQ-003.
 */
#include <stdbool.h>
#include "esp_err.h"
#include "esp_task_wdt.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "autopilot_link_data_out.h"
#include "modem_data_driver_rx.h"
#include "to_autopilot_buffer.h"

#define CHUNK_BYTES 512     /* 44 ms of the modem UART; the link splits it into frames */
#define WDT_PERIOD_MS 500   /* the task wakes at least this often to feed the watchdog */
/* The values of concurrency.yaml. */
#define TASK_PRIORITY 11
#define TASK_STACK 3072

static bool s_started; /* shortcut: not safe if two tasks start at once; main starts in order (DEC-010) */

static void to_autopilot_task(void *arg)
{
    (void)arg;
    esp_task_wdt_add(NULL);
    uint8_t chunk[CHUNK_BYTES];
    for (;;) {
        esp_task_wdt_reset();
        size_t len = 0;
        modem_data_driver_rx_read(chunk, sizeof chunk, &len, WDT_PERIOD_MS);
        size_t done = 0;
        while (done < len) { /* until the link took every byte: nothing is dropped */
            size_t sent = 0;
            esp_err_t err = autopilot_link_data_out_send(chunk + done, len - done, WDT_PERIOD_MS, &sent);
            done += sent;
            esp_task_wdt_reset();
            if (err != ESP_OK && err != ESP_ERR_TIMEOUT) {
                break; /* the link is not open: cannot happen after start, and a retry would spin */
            }
        }
    }
}

esp_err_t to_autopilot_buffer_start(void)
{
    if (s_started) {
        return ESP_OK;
    }
    esp_err_t err = modem_data_driver_open();
    if (err == ESP_OK) {
        err = autopilot_link_data_out_init();
    }
    if (err != ESP_OK) {
        return err;
    }
    if (xTaskCreate(to_autopilot_task, "to_autopilot", TASK_STACK, NULL, TASK_PRIORITY, NULL) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    s_started = true;
    return ESP_OK;
}
