#include "esp32s3_key.h"

#include <stdlib.h>
#include "driver/gpio.h"
#include "driver/rtc_io.h"

struct esp32s3_key {
    esp32s3_key_pin_t pins[ESP32S3_KEY_MAX];
    int count;
};

esp_err_t esp32s3_key_new(const esp32s3_key_config_t *config, esp32s3_key_handle_t *out)
{
    if (!config || !out || !config->keys || config->count <= 0 ||
        config->count > ESP32S3_KEY_MAX) {
        return ESP_ERR_INVALID_ARG;
    }
    struct esp32s3_key *keys = calloc(1, sizeof(*keys));
    if (!keys) return ESP_ERR_NO_MEM;

    for (int i = 0; i < config->count; ++i) {
        const esp32s3_key_pin_t *pin = &config->keys[i];
        if (rtc_gpio_is_valid_gpio(pin->gpio)) rtc_gpio_deinit(pin->gpio);
        const bool low_active = pin->active_level == 0;
        const gpio_config_t io = {
            .pin_bit_mask = 1ULL << pin->gpio,
            .mode = GPIO_MODE_INPUT,
            .pull_up_en = pin->internal_pull && low_active,
            .pull_down_en = pin->internal_pull && !low_active,
        };
        esp_err_t ret = gpio_config(&io);
        if (ret != ESP_OK) {
            free(keys);
            return ret;
        }
        keys->pins[i] = *pin;
    }
    keys->count = config->count;
    *out = keys;
    return ESP_OK;
}

esp_err_t esp32s3_key_del(esp32s3_key_handle_t keys)
{
    if (!keys) return ESP_ERR_INVALID_ARG;
    for (int i = 0; i < keys->count; ++i) gpio_reset_pin(keys->pins[i].gpio);
    free(keys);
    return ESP_OK;
}

uint32_t esp32s3_key_read(esp32s3_key_handle_t keys)
{
    uint32_t pressed = 0;
    for (int i = 0; i < keys->count; ++i) {
        if (gpio_get_level(keys->pins[i].gpio) == keys->pins[i].active_level) pressed |= 1u << i;
    }
    return pressed;
}

uint64_t esp32s3_key_gpio_mask(esp32s3_key_handle_t keys)
{
    uint64_t mask = 0;
    for (int i = 0; i < keys->count; ++i) mask |= 1ULL << keys->pins[i].gpio;
    return mask;
}

void esp32s3_key_debounce_init(esp32s3_key_debounce_t *d, uint32_t initial, uint32_t poll_ms,
                               uint32_t debounce_ms)
{
    *d = (esp32s3_key_debounce_t){
        .stable = initial,
        /* 首次发现变化到确认之间正好是去抖时间 */
        .samples = (uint8_t)(debounce_ms / (poll_ms ? poll_ms : 1) + 1),
    };
}

uint32_t esp32s3_key_debounce_update(esp32s3_key_debounce_t *d, uint32_t raw, int64_t now_us)
{
    uint32_t changed = 0;
    for (int i = 0; i < ESP32S3_KEY_MAX; ++i) {
        const uint32_t mask = 1u << i;
        if (((raw ^ d->stable) & mask) == 0) {
            d->count[i] = 0;
            continue;
        }
        if (d->count[i] == 0) d->change_us[i] = now_us;
        if (++d->count[i] < d->samples) continue;
        d->count[i] = 0;
        d->stable ^= mask;
        changed |= mask;
    }
    return changed;
}
