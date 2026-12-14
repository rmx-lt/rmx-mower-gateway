#include <stdbool.h>
#include "driver/gpio.h"
#include "led_driver.h"

#define LED_GPIO GPIO_NUM_12

static bool s_opened;

esp_err_t led_driver_open(void)
{
    if (s_opened) {
        return ESP_OK;
    }
    /* GPIO 12 is a strapping pin: level before output, so the pad never goes high.
     * https://github.com/jRmx0/esp-knowledge/blob/main/boards/t-sim7600.md#esp32--modem-wiring-gpio-map */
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
