#include "esp32s3_power.h"

#include <stdlib.h>
#include "driver/gpio.h"
#include "driver/rtc_io.h"
#include "esp_flash.h"
#include "esp_log.h"
#include "esp_pm.h"
#include "esp_sleep.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"

#define LOG_FLUSH_MS    50

#ifdef CONFIG_XTAL_FREQ
#define XTAL_FREQ_MHZ   CONFIG_XTAL_FREQ
#else
#define XTAL_FREQ_MHZ   40
#endif

static const char *TAG = "esp32s3_power";

/* ---------------- 本次启动的原因（浅睡之前记下，之后不变）---------------- */

static bool s_boot_captured;
static esp_sleep_wakeup_cause_t s_boot_cause;
static uint64_t s_boot_ext1_pins;

static void capture_boot_cause(void)
{
    if (s_boot_captured) return;
    s_boot_cause = esp_sleep_get_wakeup_cause();
    s_boot_ext1_pins = s_boot_cause == ESP_SLEEP_WAKEUP_EXT1 ? esp_sleep_get_ext1_wakeup_status() : 0;
    s_boot_captured = true;
}

static esp32s3_wake_cause_t map_cause(esp_sleep_wakeup_cause_t cause)
{
    switch (cause) {
    case ESP_SLEEP_WAKEUP_UNDEFINED: return ESP32S3_WAKE_POWER_ON;
    case ESP_SLEEP_WAKEUP_EXT0:
    case ESP_SLEEP_WAKEUP_EXT1:
    case ESP_SLEEP_WAKEUP_GPIO:      return ESP32S3_WAKE_PIN;
    case ESP_SLEEP_WAKEUP_TIMER:     return ESP32S3_WAKE_TIMER;
    default:                         return ESP32S3_WAKE_OTHER;
    }
}

esp32s3_wake_cause_t esp32s3_power_wake_cause(void)
{
    capture_boot_cause();
    return map_cause(s_boot_cause);
}

uint64_t esp32s3_power_wake_pins(void)
{
    capture_boot_cause();
    return s_boot_ext1_pins;
}

/* ---------------- 深度睡眠 ---------------- */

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

/* ---------------- 浅睡 ---------------- */

esp_err_t esp32s3_power_pm_configure(const esp32s3_power_pm_config_t *config)
{
    if (!config) return ESP_ERR_INVALID_ARG;
    capture_boot_cause();
    const esp_pm_config_t pm = {
        .max_freq_mhz = config->max_freq_mhz ? config->max_freq_mhz : CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ,
        .min_freq_mhz = config->min_freq_mhz ? config->min_freq_mhz : XTAL_FREQ_MHZ,
        .light_sleep_enable = config->light_sleep,
    };
    const esp_err_t ret = esp_pm_configure(&pm);
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "cpu %d..%d MHz, auto light sleep %s", pm.min_freq_mhz, pm.max_freq_mhz,
                 pm.light_sleep_enable ? "on" : "off");
    } else {
        ESP_LOGW(TAG, "power management not applied: %s", esp_err_to_name(ret));
    }
    return ret;
}

esp_err_t esp32s3_power_light_sleep_wake_pins(uint64_t pin_mask, bool wake_low)
{
    if (!pin_mask) return ESP_ERR_INVALID_ARG;
    const gpio_int_type_t level = wake_low ? GPIO_INTR_LOW_LEVEL : GPIO_INTR_HIGH_LEVEL;
    for (int pin = 0; pin < GPIO_NUM_MAX; ++pin) {
        if (!(pin_mask & (1ULL << pin))) continue;
        esp_err_t ret = gpio_wakeup_enable(pin, level);
        if (ret == ESP_OK) ret = gpio_sleep_sel_dis(pin);    /* 浅睡时保留上下拉，不隔离 */
        if (ret != ESP_OK) return ret;
    }
    return esp_sleep_enable_gpio_wakeup();
}

esp_err_t esp32s3_power_light_sleep_keep_pins(uint64_t pin_mask)
{
    for (int pin = 0; pin < GPIO_NUM_MAX; ++pin) {
        if (!(pin_mask & (1ULL << pin))) continue;
        const esp_err_t ret = gpio_sleep_sel_dis(pin);
        if (ret != ESP_OK) return ret;
    }
    return ESP_OK;
}

esp32s3_wake_cause_t esp32s3_power_light_sleep(uint64_t timer_us)
{
    capture_boot_cause();
    if (timer_us) esp_sleep_enable_timer_wakeup(timer_us);
    const esp_err_t ret = esp_light_sleep_start();
    /* 定时唤醒只用于这一次，不留给之后的自动浅睡或深度睡眠 */
    if (timer_us) esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_TIMER);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "light sleep rejected: %s", esp_err_to_name(ret));
        return ESP32S3_WAKE_OTHER;
    }
    return map_cause(esp_sleep_get_wakeup_cause());
}

/* ---------------- 唤醒锁 ---------------- */

struct esp32s3_power_lock {
    esp_pm_lock_handle_t pm;    /* 未开 CONFIG_PM_ENABLE 时为 NULL，acquire / release 不做事 */
};

esp_err_t esp32s3_power_lock_new(const char *name, esp32s3_power_lock_handle_t *out)
{
    if (!out) return ESP_ERR_INVALID_ARG;
    struct esp32s3_power_lock *lock = calloc(1, sizeof(*lock));
    if (!lock) return ESP_ERR_NO_MEM;
#if CONFIG_PM_ENABLE
    const esp_err_t ret = esp_pm_lock_create(ESP_PM_NO_LIGHT_SLEEP, 0, name ? name : "esp32s3_power",
                                             &lock->pm);
    if (ret != ESP_OK) {
        free(lock);
        return ret;
    }
#else
    (void)name;
#endif
    *out = lock;
    return ESP_OK;
}

esp_err_t esp32s3_power_lock_del(esp32s3_power_lock_handle_t lock)
{
    if (!lock) return ESP_ERR_INVALID_ARG;
    if (lock->pm) {
        const esp_err_t ret = esp_pm_lock_delete(lock->pm);    /* 仍被持有时失败 */
        if (ret != ESP_OK) return ret;
    }
    free(lock);
    return ESP_OK;
}

esp_err_t esp32s3_power_lock_acquire(esp32s3_power_lock_handle_t lock)
{
    if (!lock) return ESP_ERR_INVALID_ARG;
    return lock->pm ? esp_pm_lock_acquire(lock->pm) : ESP_OK;
}

esp_err_t esp32s3_power_lock_release(esp32s3_power_lock_handle_t lock)
{
    if (!lock) return ESP_ERR_INVALID_ARG;
    return lock->pm ? esp_pm_lock_release(lock->pm) : ESP_OK;
}

/* ---------------- 其他 ---------------- */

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
