#include "esp32s3_key.h"

#include <stdlib.h>
#include "driver/gpio.h"
#include "driver/rtc_io.h"
#include "esp_attr.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

struct esp32s3_key {
    esp32s3_key_pin_t pins[ESP32S3_KEY_MAX];
    int count;
    SemaphoreHandle_t pressed;      /* wait_press 第一次调用时创建；ISR 给出 */
};

/* 电平中断：只要键按住就会一直触发，所以进来先关掉全部按键中断，由等待的任务处理 */
static void IRAM_ATTR key_isr(void *arg)
{
    struct esp32s3_key *keys = arg;
    for (int i = 0; i < keys->count; ++i) gpio_intr_disable(keys->pins[i].gpio);
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(keys->pressed, &woken);
    if (woken) portYIELD_FROM_ISR();
}

static void key_intr_disable_all(struct esp32s3_key *keys)
{
    for (int i = 0; i < keys->count; ++i) gpio_intr_disable(keys->pins[i].gpio);
}

static esp_err_t key_isr_setup(struct esp32s3_key *keys)
{
    keys->pressed = xSemaphoreCreateBinary();
    if (!keys->pressed) return ESP_ERR_NO_MEM;
    esp_err_t ret = gpio_install_isr_service(0);
    if (ret == ESP_ERR_INVALID_STATE) ret = ESP_OK;     /* 别的组件已安装 */
    for (int i = 0; ret == ESP_OK && i < keys->count; ++i) {
        gpio_intr_disable(keys->pins[i].gpio);
        ret = gpio_isr_handler_add(keys->pins[i].gpio, key_isr, keys);
    }
    if (ret != ESP_OK) {
        for (int i = 0; i < keys->count; ++i) gpio_isr_handler_remove(keys->pins[i].gpio);
        vSemaphoreDelete(keys->pressed);
        keys->pressed = NULL;
    }
    return ret;
}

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
    if (keys->pressed) {
        key_intr_disable_all(keys);
        for (int i = 0; i < keys->count; ++i) gpio_isr_handler_remove(keys->pins[i].gpio);
        vSemaphoreDelete(keys->pressed);
    }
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

bool esp32s3_key_wait_press(esp32s3_key_handle_t keys, int timeout_ms)
{
    if (!keys) return false;
    if (esp32s3_key_read(keys)) return true;
    if (!keys->pressed && key_isr_setup(keys) != ESP_OK) return false;

    xSemaphoreTake(keys->pressed, 0);       /* 清掉上一次遗留的信号 */
    for (int i = 0; i < keys->count; ++i) {
        const esp32s3_key_pin_t *pin = &keys->pins[i];
        gpio_set_intr_type(pin->gpio, pin->active_level ? GPIO_INTR_HIGH_LEVEL : GPIO_INTR_LOW_LEVEL);
        gpio_intr_enable(pin->gpio);
    }
    /* 开中断之前刚好按下的情况，电平中断开启后会立即触发，不会漏 */
    const TickType_t ticks = timeout_ms < 0 ? portMAX_DELAY : pdMS_TO_TICKS(timeout_ms);
    xSemaphoreTake(keys->pressed, ticks);
    key_intr_disable_all(keys);
    return esp32s3_key_read(keys) != 0;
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
