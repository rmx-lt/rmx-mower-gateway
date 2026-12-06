/* modem_operation_driver.h: PWRKEY (4), FLIGHT (25), DTR (32) out, STATUS (34) in. F-REQ-003, F-REQ-004, F-REQ-011. */
#include <stdbool.h>
#include "driver/gpio.h"
#include "modem_operation_driver.h"

#define PWRKEY_GPIO GPIO_NUM_4
#define FLIGHT_GPIO GPIO_NUM_25
#define DTR_GPIO GPIO_NUM_32
#define STATUS_GPIO GPIO_NUM_34

static bool s_opened; /* shortcut: not safe if two tasks open at once; main opens in order (DEC-010) */

static gpio_num_t pin_gpio(modem_operation_driver_pin_t pin)
{
    switch (pin) {
    case MODEM_OPERATION_DRIVER_PIN_PWRKEY: return PWRKEY_GPIO;
    case MODEM_OPERATION_DRIVER_PIN_FLIGHT: return FLIGHT_GPIO;
    case MODEM_OPERATION_DRIVER_PIN_DTR: return DTR_GPIO;
    default: return GPIO_NUM_NC;
    }
}

/* The output level is set before the pad becomes an output, so no pin glitches. The pad stays an input too, so
 * read can show the level the pad really has. */
static esp_err_t open_output(gpio_num_t gpio, int level)
{
    esp_err_t err = gpio_set_level(gpio, level);
    if (err == ESP_OK) {
        const gpio_config_t cfg = {.pin_bit_mask = 1ULL << gpio, .mode = GPIO_MODE_INPUT_OUTPUT};
        err = gpio_config(&cfg);
    }
    return err;
}

esp_err_t modem_operation_driver_open(void)
{
    if (s_opened) {
        return ESP_OK;
    }
    esp_err_t err = open_output(PWRKEY_GPIO, 0); /* never pulsed here: a pulse toggles the modem's power (F-REQ-011) */
    if (err == ESP_OK) {
        err = open_output(FLIGHT_GPIO, 1);
    }
    if (err == ESP_OK) {
        err = open_output(DTR_GPIO, 0);
    }
    if (err == ESP_OK) {
        const gpio_config_t cfg = {.pin_bit_mask = 1ULL << STATUS_GPIO, .mode = GPIO_MODE_INPUT}; /* GPIO 34 has no pull */
        err = gpio_config(&cfg);
    }
    s_opened = err == ESP_OK;
    return err;
}

esp_err_t modem_operation_driver_write(modem_operation_driver_pin_t pin, bool high)
{
    gpio_num_t gpio = pin_gpio(pin);
    if (gpio == GPIO_NUM_NC) {
        return ESP_ERR_INVALID_ARG;
    }
    return s_opened ? gpio_set_level(gpio, high) : ESP_ERR_INVALID_STATE;
}

esp_err_t modem_operation_driver_read(modem_operation_driver_levels_t *out)
{
    if (out == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (!s_opened) {
        return ESP_ERR_INVALID_STATE;
    }
    out->status = gpio_get_level(STATUS_GPIO);
    out->pwrkey = gpio_get_level(PWRKEY_GPIO);
    out->flight = gpio_get_level(FLIGHT_GPIO);
    out->dtr = gpio_get_level(DTR_GPIO);
    return ESP_OK;
}
