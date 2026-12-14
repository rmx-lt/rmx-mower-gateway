/* app_main: the start order is modem_control, led, modem_bridge, then STARTED. The task watchdog comes from the
 * configuration. F-REQ-010, F-REQ-011, NF-REQ-001. */
#include "esp_err.h"
#include "esp_log.h"
#include "led.h"
#include "modem_bridge.h"
#include "modem_control.h"

static const char *TAG = "main";

void app_main(void)
{
    /* A failed start aborts and restarts the gateway; the pins come back to the safe state and PWRKEY is never pulsed. */
    ESP_ERROR_CHECK(modem_control_init()); /* first: the modem pins in the safe state (F-REQ-011) */
    ESP_ERROR_CHECK(led_init());
    ESP_ERROR_CHECK(modem_bridge_init());
    ESP_ERROR_CHECK(modem_control_send_started());
    ESP_LOGI(TAG, "started");
}
