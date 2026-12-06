/* led.h: LED_SET from the link turns the user LED on or off, then STATUS reports it in bit 4 (wiki Mower-Protocol
 * §14.3). F-REQ-005. */
#include <stdbool.h>
#include "esp_err.h"
#include "autopilot_link_led.h"
#include "autopilot_link_status.h"
#include "led.h"
#include "led_driver.h"

/* Runs in the link's RX task: a GPIO write and one STATUS frame, which waits at most for the control channel's short
 * send timeout. */
static void on_led_set(bool on, void *ctx)
{
    (void)ctx;
    if (led_driver_write(on) == ESP_OK) {
        autopilot_link_status_report(AUTOPILOT_LINK_STATUS_LED, on ? AUTOPILOT_LINK_STATUS_LED : 0);
    }
}

esp_err_t led_init(void)
{
    esp_err_t err = led_driver_open(); /* LED off (§14.5) */
    if (err == ESP_OK) {
        err = autopilot_link_led_init();
    }
    if (err == ESP_OK) {
        err = autopilot_link_status_init();
    }
    return err == ESP_OK ? autopilot_link_led_set_handler(on_led_set, NULL) : err;
}
