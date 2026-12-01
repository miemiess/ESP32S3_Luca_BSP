#include "esp32s3_power.h"

#include "driver/gpio.h"
#include "driver/rtc_io.h"
#include "esp_flash.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define LOG_FLUSH_MS    50

static const char *TAG = "esp32s3_power";

esp32s3_wake_cause_t esp32s3_power_wake_cause(void)
{
    switch (esp_sleep_get_wakeup_cause()) {
    case ESP_SLEEP_WAKEUP_UNDEFINED: return ESP32S3_WAKE_POWER_ON;
    case ESP_SLEEP_WAKEUP_EXT0:
    case ESP_SLEEP_WAKEUP_EXT1:      return ESP32S3_WAKE_PIN;
    case ESP_SLEEP_WAKEUP_TIMER:     return ESP32S3_WAKE_TIMER;
    default:                         return ESP32S3_WAKE_OTHER;
    }
}

uint64_t esp32s3_power_wake_pins(void)
{
    return esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT1
               ? esp_sleep_get_ext1_wakeup_status()
               : 0;
}

void esp32s3_power_deep_sleep(uint64_t pin_mask, bool wake_low, uint64_t timer_us,
                              const char *reason)
{
    if (pin_mask) {
        /* 睡眠期间用 RTC 上拉 / 下拉把唤醒引脚保持在非唤醒电平 */
        for (int pin = 0; pin < GPIO_NUM_MAX; ++pin) {
            if (!(pin_mask & (1ULL << pin)) || !rtc_gpio_is_valid_gpio(pin)) continue;
            rtc_gpio_init(pin);
            rtc_gpio_set_direction(pin, RTC_GPIO_MODE_INPUT_ONLY);
            if (wake_low) {
                rtc_gpio_pullup_en(pin);
                rtc_gpio_pulldown_dis(pin);
            } else {
                rtc_gpio_pulldown_en(pin);
                rtc_gpio_pullup_dis(pin);
            }
        }
        esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);
        esp_sleep_enable_ext1_wakeup(pin_mask, wake_low ? ESP_EXT1_WAKEUP_ANY_LOW
                                                        : ESP_EXT1_WAKEUP_ANY_HIGH);
    }
    if (timer_us) esp_sleep_enable_timer_wakeup(timer_us);
    ESP_LOGI(TAG, "entering deep sleep (%s)", reason ? reason : "-");
    vTaskDelay(pdMS_TO_TICKS(LOG_FLUSH_MS));
    esp_deep_sleep_start();
}

void esp32s3_power_restart(void)
{
    vTaskDelay(pdMS_TO_TICKS(LOG_FLUSH_MS));
    esp_restart();
}

uint32_t esp32s3_power_flash_size(void)
{
    uint32_t bytes = 0;
    return esp_flash_get_size(NULL, &bytes) == ESP_OK ? bytes : 0;
}
