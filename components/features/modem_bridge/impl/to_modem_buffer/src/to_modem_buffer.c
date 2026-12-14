/*
 * modem_bridge.h: the to-modem path. The modem channel puts the bytes from the autopilot in a stream buffer;
 * the task to_modem writes them to UART1. The flow control hears the free space after each change. The
 * bytes go through unchanged and are never logged.
 */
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

/* PAUSE leaves 2048 bytes free: the 1024 bytes the autopilot may still send (§14.4), and 1024 to spare. RESUME at
 * half (4096 free) leaves 4096 bytes, 350 ms of the modem UART, so it never runs dry while the autopilot restarts. */
#define BUFFER_BYTES 8192
#define CHUNK_BYTES 256     /* 22 ms on UART1 */
#define WDT_PERIOD_MS 500   /* the task wakes at least this often to feed the watchdog */

static const char *TAG = "to_modem";

static struct {
    bool started; /* shortcut: not safe if two tasks call init at once; main does it in order */
    StreamBufferHandle_t buf; /* one writer (the link's RX task), one reader (to_modem): no lock needed */
    StaticSemaphore_t lock_buf;
    SemaphoreHandle_t lock; /* guards `dropped`; reading and telling the free space is one step, in order */
    uint32_t dropped;
} s;

/* Adds `lost` to the dropped bytes and tells the free space; returns the dropped bytes so far. */
static uint32_t report_free(size_t lost)
{
    xSemaphoreTake(s.lock, portMAX_DELAY);
    s.dropped += lost;
    uint32_t dropped = s.dropped;
    flow_control_update(xStreamBufferSpacesAvailable(s.buf)); /* a failed send is decided again at the next update */
    xSemaphoreGive(s.lock);
    return dropped;
}

/* Runs in the link's RX task: copy and return. */
static void on_modem_bytes(const uint8_t *data, size_t len, void *ctx)
{
    (void)ctx;
    size_t n = xStreamBufferSend(s.buf, data, len, 0);
    report_free(len - n); /* bytes lost only when the autopilot sent more than 1024 bytes after PAUSE (§14.4) */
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
            modem_data_driver_tx_write(chunk, n); /* waits for space in the UART's TX ring, about 180 ms at most */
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
        return ESP_ERR_NO_MEM; /* shortcut: a failed start leaves its buffer behind: no close, no recovery owner yet */
    }
    err = to_autopilot_buffer_start(tasks->to_autopilot_priority, tasks->to_autopilot_stack);
    if (err == ESP_OK) {
        err = autopilot_link_data_in_set_receiver(on_modem_bytes, NULL); /* last: bytes from before are lost (§14.5) */
    }
    s.started = err == ESP_OK;
    return err;
}
