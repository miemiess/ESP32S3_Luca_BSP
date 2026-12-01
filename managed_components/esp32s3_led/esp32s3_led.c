#include "esp32s3_led.h"

#include <stdlib.h>
#include "driver/gpio.h"

struct esp32s3_led {
    int gpio;
    int on_level;
    volatile bool on;
};

esp_err_t esp32s3_led_new(const esp32s3_led_config_t *config, esp32s3_led_handle_t *out)
{
    if (!config || !out) return ESP_ERR_INVALID_ARG;
    struct esp32s3_led *led = calloc(1, sizeof(*led));
    if (!led) return ESP_ERR_NO_MEM;
    led->gpio = config->gpio;
    led->on_level = config->on_level ? 1 : 0;

    gpio_set_level(led->gpio, !led->on_level);
    const gpio_config_t io = {.pin_bit_mask = 1ULL << led->gpio, .mode = GPIO_MODE_OUTPUT};
    esp_err_t ret = gpio_config(&io);
    if (ret != ESP_OK) {
        free(led);
        return ret;
    }
    gpio_set_level(led->gpio, !led->on_level);
    *out = led;
    return ESP_OK;
}

esp_err_t esp32s3_led_del(esp32s3_led_handle_t led)
{
    if (!led) return ESP_ERR_INVALID_ARG;
    gpio_set_level(led->gpio, !led->on_level);     /* 保持输出熄灭；不复位引脚，复位会打开上拉 */
    free(led);
    return ESP_OK;
}

void esp32s3_led_set(esp32s3_led_handle_t led, bool on)
{
    led->on = on;
    gpio_set_level(led->gpio, on ? led->on_level : !led->on_level);
}

void esp32s3_led_toggle(esp32s3_led_handle_t led)
{
    esp32s3_led_set(led, !led->on);
}

bool esp32s3_led_is_on(esp32s3_led_handle_t led)
{
    return led->on;
}
