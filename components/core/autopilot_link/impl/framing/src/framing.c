/*
 * framing.h and autopilot_link.h: the frames on UART2 (wiki Mower-Protocol §14.1), over the pure codec in frame_codec.c.
 * Two tasks: framing_rx checks the frames and calls the receiver of their channel, framing_tx sends the frames,
 * control frames before modem frames. Both are on the task watchdog.
 */
#include <stdbool.h>
#include <string.h>
#include "driver/uart.h"
#include "esp_log.h"
#include "esp_task_wdt.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "autopilot_link.h"
#include "frame_codec.h"
#include "framing.h"

/* The pure codec has no ESP-IDF header, so it repeats these values: the build fails if the copies drift. */
_Static_assert(FRAME_CHANNEL_MODEM == FRAMING_CHANNEL_MODEM && FRAME_CHANNEL_CONTROL == FRAMING_CHANNEL_CONTROL &&
                   FRAME_PAYLOAD_MAX == FRAMING_PAYLOAD_MAX,
               "frame_codec.h and framing.h differ");

#define BRIDGE_UART UART_NUM_2
#define BRIDGE_TX_GPIO 23
#define BRIDGE_RX_GPIO 19
#define BRIDGE_BAUD 921600


/* The autopilot sends at up to 92 KB/s; the ring gives framing_rx 44 ms to run, the UART's FIFO alone only 1.4 ms. */
#define RX_RING_BYTES 4096
#define TX_RING_BYTES 1024
#define QUEUE_FRAMES 8      /* per channel; a frame of modem bytes leaves in 2.8 ms, so 8 are 22 ms of link */
#define WDT_PERIOD_MS 500   /* a task wakes at least this often to feed the watchdog */
#define LOG_PERIOD_MS 1000  /* bad frames are counted always and logged at most this often */

static const char *TAG = "framing";

typedef struct {
    uint8_t len;
    uint8_t data[FRAMING_PAYLOAD_MAX];
} tx_item_t;

enum { Q_CONTROL, Q_MODEM, Q_COUNT };

static struct {
    bool opened; /* shortcut: not safe if two tasks open at once; main opens in order */
    QueueHandle_t queue[Q_COUNT];
    TaskHandle_t tx_task;
    frame_deframer_t deframer;
    framing_receiver_t receiver[3]; /* by channel value; 0 is unused */
    void *receiver_ctx[3];
} s;

static portMUX_TYPE s_receiver_lock = portMUX_INITIALIZER_UNLOCKED;

static bool channel_ok(framing_channel_t channel)
{
    return channel == FRAMING_CHANNEL_MODEM || channel == FRAMING_CHANNEL_CONTROL;
}

/* Wait up to `timeout_ms` for a first byte, then take what the UART already holds: uart_read_bytes would wait for
 * all it is asked for, and a byte would wait for its neighbours. */
static size_t read_available(uint8_t *buf, size_t cap, uint32_t timeout_ms)
{
    if (uart_read_bytes(BRIDGE_UART, buf, 1, pdMS_TO_TICKS(timeout_ms)) != 1) {
        return 0;
    }
    size_t more = 0;
    uart_get_buffered_data_len(BRIDGE_UART, &more);
    if (more > cap - 1) {
        more = cap - 1;
    }
    int n = more > 0 ? uart_read_bytes(BRIDGE_UART, buf + 1, more, 0) : 0;
    return 1 + (size_t)(n > 0 ? n : 0);
}

static void dispatch(const frame_t *f)
{
    framing_receiver_t r;
    void *ctx;
    portENTER_CRITICAL(&s_receiver_lock);
    r = s.receiver[f->channel];
    ctx = s.receiver_ctx[f->channel];
    portEXIT_CRITICAL(&s_receiver_lock);
    if (r != NULL) {
        r(f->payload, f->len, ctx);
    } /* else dropped: no receiver */
}

static void framing_rx_task(void *arg)
{
    (void)arg;
    esp_task_wdt_add(NULL);
    uint8_t buf[128];
    uint32_t dropped = 0, logged_at = 0;
    for (;;) {
        esp_task_wdt_reset();
        size_t n = read_available(buf, sizeof buf, WDT_PERIOD_MS);
        for (size_t i = 0; i < n; i++) {
            frame_t f;
            frame_result_t r = frame_deframer_push(&s.deframer, buf[i], &f);
            if (r == FRAME_OK) {
                dispatch(&f);
            } else if (r != FRAME_PENDING && r != FRAME_EMPTY) {
                dropped++; /* the frame is gone, the next one starts at the next 0x00 */
            }
        }
        uint32_t now = xTaskGetTickCount() * portTICK_PERIOD_MS;
        if (dropped > 0 && now - logged_at >= LOG_PERIOD_MS) {
            ESP_LOGW(TAG, "dropped %u bad frame(s) from the autopilot", (unsigned)dropped);
            dropped = 0;
            logged_at = now;
        }
    }
}

static void framing_tx_task(void *arg)
{
    (void)arg;
    esp_task_wdt_add(NULL);
    for (;;) {
        esp_task_wdt_reset();
        tx_item_t item;
        /* The control queue is looked at first after every frame, so a PAUSE waits for one frame at most. */
        uint8_t channel = FRAME_CHANNEL_CONTROL;
        if (xQueueReceive(s.queue[Q_CONTROL], &item, 0) != pdTRUE) {
            channel = FRAME_CHANNEL_MODEM;
            if (xQueueReceive(s.queue[Q_MODEM], &item, 0) != pdTRUE) {
                ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(WDT_PERIOD_MS));
                continue;
            }
        }
        uint8_t wire[FRAME_WIRE_MAX];
        size_t n = frame_encode(channel, item.data, item.len, wire, sizeof wire);
        if (n > 0) {
            uart_write_bytes(BRIDGE_UART, wire, n);
        }
    }
}

static esp_err_t open_uart(void)
{
    const uart_config_t cfg = {
        .baud_rate = BRIDGE_BAUD,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    esp_err_t err = uart_driver_install(BRIDGE_UART, RX_RING_BYTES, TX_RING_BYTES, 0, NULL, 0);
    if (err != ESP_OK) {
        return err;
    }
    err = uart_param_config(BRIDGE_UART, &cfg);
    if (err == ESP_OK) {
        err = uart_set_pin(BRIDGE_UART, BRIDGE_TX_GPIO, BRIDGE_RX_GPIO, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    }
    if (err != ESP_OK) {
        uart_driver_delete(BRIDGE_UART);
    }
    return err;
}

esp_err_t autopilot_link_init(const autopilot_link_tasks_t *tasks)
{
    if (s.opened) {
        return ESP_OK;
    }
    if (tasks == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    for (int i = 0; i < Q_COUNT; i++) {
        if (s.queue[i] == NULL) {
            s.queue[i] = xQueueCreate(QUEUE_FRAMES, sizeof(tx_item_t));
            if (s.queue[i] == NULL) {
                return ESP_ERR_NO_MEM;
            }
        }
    }
    frame_deframer_init(&s.deframer);
    esp_err_t err = open_uart();
    if (err != ESP_OK) {
        return err;
    }
    if (xTaskCreate(framing_tx_task, "framing_tx", tasks->tx_stack, NULL, tasks->tx_priority, &s.tx_task) != pdPASS ||
        xTaskCreate(framing_rx_task, "framing_rx", tasks->rx_stack, NULL, tasks->rx_priority, NULL) != pdPASS) {
        /* shortcut: a failed start leaves its tasks and queues behind, and gives up: no close, no recovery owner yet */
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
    tx_item_t item = {.len = (uint8_t)len};
    memcpy(item.data, payload, len);
    QueueHandle_t q = s.queue[channel == FRAMING_CHANNEL_CONTROL ? Q_CONTROL : Q_MODEM];
    if (xQueueSend(q, &item, pdMS_TO_TICKS(timeout_ms)) != pdTRUE) {
        return ESP_ERR_TIMEOUT;
    }
    xTaskNotifyGive(s.tx_task);
    return ESP_OK;
}

esp_err_t framing_ioctl_set_receiver(framing_channel_t channel, framing_receiver_t receiver, void *ctx)
{
    if (!channel_ok(channel)) {
        return ESP_ERR_INVALID_ARG;
    }
    portENTER_CRITICAL(&s_receiver_lock);
    s.receiver[channel] = receiver;
    s.receiver_ctx[channel] = ctx;
    portEXIT_CRITICAL(&s_receiver_lock);
    return ESP_OK;
}
