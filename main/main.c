/* app_main: the start order is the bridge link, modem_control, modem_bridge, led, then STARTED. The task watchdog
 * comes from the configuration, the task numbers from tasks_config.h. */

#include "autopilot_link.h"
#include "esp_err.h"
#include "esp_log.h"
#include "led.h"
#include "modem_bridge.h"
#include "modem_control.h"
#include "tasks_config.h"

static const char *TAG = "main";

void app_main(void)
{
    const autopilot_link_tasks_t link = {
        .rx_priority = TASK_FRAMING_RX_PRIORITY, .rx_stack = TASK_FRAMING_RX_STACK,
        .tx_priority = TASK_FRAMING_TX_PRIORITY, .tx_stack = TASK_FRAMING_TX_STACK};
    const modem_bridge_tasks_t bridge = {
        .to_modem_priority = TASK_TO_MODEM_PRIORITY, .to_modem_stack = TASK_TO_MODEM_STACK,
        .to_autopilot_priority = TASK_TO_AUTOPILOT_PRIORITY, .to_autopilot_stack = TASK_TO_AUTOPILOT_STACK};

    /* A failed start aborts and restarts the gateway; the pins come back to the safe state and PWRKEY is never pulsed. */
    /* The task owners first, the link before any task that sends: */
    ESP_ERROR_CHECK(autopilot_link_init(&link));
    ESP_ERROR_CHECK(modem_control_init(TASK_MODEM_CONTROL_PRIORITY, TASK_MODEM_CONTROL_STACK)); /* the safe pins */
    ESP_ERROR_CHECK(modem_bridge_init(&bridge));
    ESP_ERROR_CHECK(led_init());
    ESP_ERROR_CHECK(modem_control_send_started());
    ESP_LOGI(TAG, "started");
}
