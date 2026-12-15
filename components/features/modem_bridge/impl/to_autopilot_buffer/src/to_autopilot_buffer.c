#include <stdbool.h>
#include "esp_err.h"
#include "esp_log.h"
#include "esp_task_wdt.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "autopilot_link_data_out.h"
#include "modem_data_driver_rx.h"
#include "to_autopilot_buffer.h"

#define CHUNK_BYTES 512
#define WDT_PERIOD_MS 500

static const char *TAG = "to_autopilot";

static bool s_started;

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
        /* The modem cannot be paused: keep these bytes until the link takes them; the next wait in the UART's ring. */
        while (done < len) {
            size_t sent = 0;
            esp_err_t err = autopilot_link_data_out_send(chunk + done, len - done, WDT_PERIOD_MS, &sent);
            done += sent;
            esp_task_wdt_reset();
            if (err != ESP_OK && err != ESP_ERR_TIMEOUT) {
                ESP_LOGE(TAG, "%u byte(s) from the modem lost: %s", (unsigned)(len - done), esp_err_to_name(err));
                break; /* the link is not open: a retry would spin */
            }
        }
    }
}

esp_err_t to_autopilot_buffer_start(uint32_t task_priority, uint32_t task_stack)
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
    if (xTaskCreate(to_autopilot_task, "to_autopilot", task_stack, NULL, task_priority, NULL) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    s_started = true;
    return ESP_OK;
}
