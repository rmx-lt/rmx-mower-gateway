/*
 * modem_data_driver*.h: the modem's data link on UART1 (F-REQ-001). The bytes are passed unchanged and never logged
 * (NF-REQ-004): nothing in this file prints, counts or looks at a byte.
 */
#include <stdbool.h>
#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "modem_data_driver.h"
#include "modem_data_driver_rx.h"
#include "modem_data_driver_tx.h"

#define MODEM_UART UART_NUM_1
#define MODEM_TX_GPIO 27
#define MODEM_RX_GPIO 26
#define MODEM_BAUD 115200
/* The modem sends about 11.5 KB/s and cannot be paused. The to-autopilot task empties this ring at 92 KB/s, so a few
 * KB hold it through a late task (NF-REQ-002). */
#define RX_RING_BYTES 4096
#define TX_RING_BYTES 2048

static bool s_opened; /* shortcut: not safe if two tasks open at once; main opens in order (DEC-010) */

esp_err_t modem_data_driver_open(void)
{
    if (s_opened) {
        return ESP_OK;
    }
    const uart_config_t cfg = {
        .baud_rate = MODEM_BAUD,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    esp_err_t err = uart_driver_install(MODEM_UART, RX_RING_BYTES, TX_RING_BYTES, 0, NULL, 0);
    if (err == ESP_OK) {
        err = uart_param_config(MODEM_UART, &cfg);
    }
    if (err == ESP_OK) {
        err = uart_set_pin(MODEM_UART, MODEM_TX_GPIO, MODEM_RX_GPIO, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    }
    if (err != ESP_OK) {
        uart_driver_delete(MODEM_UART);
        return err;
    }
    s_opened = true;
    return ESP_OK;
}

esp_err_t modem_data_driver_rx_read(uint8_t *buf, size_t cap, size_t *len, uint32_t timeout_ms)
{
    if (buf == NULL || len == NULL || cap == 0) {
        return ESP_ERR_INVALID_ARG;
    }
    *len = 0;
    if (!s_opened) {
        return ESP_ERR_INVALID_STATE;
    }
    /* uart_read_bytes waits for all the bytes it is asked for, so wait for the first one and then take only what
     * is already there: a byte then waits no longer than the task needs to wake (NF-REQ-003). */
    int n = uart_read_bytes(MODEM_UART, buf, 1, pdMS_TO_TICKS(timeout_ms));
    if (n < 0) {
        return ESP_FAIL;
    }
    if (n == 0) {
        return ESP_ERR_TIMEOUT;
    }
    size_t more = 0;
    uart_get_buffered_data_len(MODEM_UART, &more);
    if (more > cap - 1) {
        more = cap - 1;
    }
    if (more > 0) {
        int m = uart_read_bytes(MODEM_UART, buf + 1, more, 0);
        n += m > 0 ? m : 0;
    }
    *len = (size_t)n;
    return ESP_OK;
}

esp_err_t modem_data_driver_tx_write(const uint8_t *data, size_t len)
{
    if (data == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (!s_opened) {
        return ESP_ERR_INVALID_STATE;
    }
    /* With a TX ring, uart_write_bytes copies into it and waits for space until all bytes are in. */
    return uart_write_bytes(MODEM_UART, data, len) == (int)len ? ESP_OK : ESP_FAIL;
}
