#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_err.h"
#include "esp_log.h"

#define MODEM_UART UART_NUM_1
#define MODEM_TX_GPIO 27

/* app_main of main/main.c, renamed by CMakeLists.txt */
void gateway_app_main(void);

void app_main(void)
{
    gateway_app_main();
    /* In loopback the UART still drives its TX pin: detach it, so that the modem does not get the test stream. */
    ESP_ERROR_CHECK(gpio_reset_pin(MODEM_TX_GPIO));
    ESP_ERROR_CHECK(uart_set_loop_back(MODEM_UART, true));
    ESP_LOGI("wire_loopback", "the modem UART is in loopback");
}
