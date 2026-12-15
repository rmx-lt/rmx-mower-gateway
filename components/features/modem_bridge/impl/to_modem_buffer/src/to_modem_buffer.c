#include <stdbool.h>
#include "esp_err.h"
#include "esp_log.h"
#include "esp_task_wdt.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/stream_buffer.h"
#include "freertos/task.h"
#include "autopilot_link_data_in.h"
#include "flow_control.h"
#include "modem_bridge.h"
#include "modem_data_driver_tx.h"
#include "to_autopilot_buffer.h"

/* RESUME goes out at half: 4096 bytes are 355 ms of the modem UART, so it does not run dry before more arrive. */
#define BUFFER_BYTES 8192
#define CHUNK_BYTES 256
#define WDT_PERIOD_MS 500

static const char *TAG = "to_modem";

static struct {
    bool started;
    StreamBufferHandle_t buf; /* FreeRTOS stream buffers are safe only with one writer and one reader */
    StaticSemaphore_t lock_buf;
    SemaphoreHandle_t lock; /* two tasks read and report the free space: one step, so the reports keep their order */
    uint32_t dropped;
} s;

static uint32_t report_free(size_t lost)
{
    xSemaphoreTake(s.lock, portMAX_DELAY);
    s.dropped += lost;
    uint32_t dropped = s.dropped;
    flow_control_update(xStreamBufferSpacesAvailable(s.buf)); /* a failed send is decided again at the next update */
    xSemaphoreGive(s.lock);
    return dropped;
}

static void on_modem_bytes(const uint8_t *data, size_t len, void *ctx)
{
    (void)ctx;
    size_t n = xStreamBufferSend(s.buf, data, len, 0);
    report_free(len - n);
}

static void to_modem_task(void *arg)
{
    (void)arg;
    esp_task_wdt_add(NULL);
    uint8_t chunk[CHUNK_BYTES];
    uint32_t logged = 0;
    for (;;) {
        esp_task_wdt_reset();
        size_t n = xStreamBufferReceive(s.buf, chunk, sizeof chunk, pdMS_TO_TICKS(WDT_PERIOD_MS));
        uint32_t dropped = report_free(0);
        if (n > 0) {
            modem_data_driver_tx_write(chunk, n);
        }
        if (dropped != logged) {
            ESP_LOGW(TAG, "%u byte(s) from the autopilot lost: the buffer was full", (unsigned)(dropped - logged));
            logged = dropped;
        }
    }
}

esp_err_t modem_bridge_init(const modem_bridge_tasks_t *tasks)
{
    if (s.started) {
        return ESP_OK;
    }
    if (tasks == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    esp_err_t err = modem_data_driver_open();
    if (err == ESP_OK) {
        err = flow_control_init(BUFFER_BYTES);
    }
    if (err == ESP_OK) {
        err = autopilot_link_data_in_init();
    }
    if (err != ESP_OK) {
        return err;
    }
    s.lock = xSemaphoreCreateMutexStatic(&s.lock_buf);
    s.buf = xStreamBufferCreate(BUFFER_BYTES, 1);
    if (s.buf == NULL ||
        xTaskCreate(to_modem_task, "to_modem", tasks->to_modem_stack, NULL, tasks->to_modem_priority, NULL) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    err = to_autopilot_buffer_start(tasks->to_autopilot_priority, tasks->to_autopilot_stack);
    if (err == ESP_OK) {
        err = autopilot_link_data_in_set_receiver(on_modem_bytes, NULL);
    }
    s.started = err == ESP_OK;
    return err;
}
