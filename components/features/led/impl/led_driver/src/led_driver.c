/* led_driver.h: the user LED on GPIO 12 (F-REQ-005). */
#include <stdbool.h>
#include "driver/gpio.h"
#include "led_driver.h"

#define LED_GPIO GPIO_NUM_12

static bool s_opened; /* shortcut: not safe if two tasks open at once; main opens in order (DEC-010) */

esp_err_t led_driver_open(void)
{
    if (s_opened) {
        return ESP_OK;
    }
    /* Level first, then output: GPIO 12 is a strapping pin and the pad never goes high on the way. */
    esp_err_t err = gpio_set_level(LED_GPIO, 0);
    if (err == ESP_OK) {
        const gpio_config_t cfg = {.pin_bit_mask = 1ULL << LED_GPIO, .mode = GPIO_MODE_OUTPUT};
        err = gpio_config(&cfg);
    }
    s_opened = err == ESP_OK;
    return err;
}

esp_err_t led_driver_write(bool on)
{
    return s_opened ? gpio_set_level(LED_GPIO, on) : ESP_ERR_INVALID_STATE;
}
