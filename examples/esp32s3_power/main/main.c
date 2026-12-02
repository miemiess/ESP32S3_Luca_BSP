/* esp32s3_power 例程（默认用开发板的 BOOT 键 GPIO0）：
 *  1. 打开自动浅睡，按键作为浅睡唤醒源；主任务用 esp32s3_key_wait_press() 等按键，空闲时芯片自动浅睡；
 *  2. 按 3 次后手动浅睡，5 秒后或按键唤醒；
 *  3. 然后深度睡眠，10 秒后定时唤醒或按键提前唤醒（芯片重新启动）。
 * 自动浅睡需要 sdkconfig.defaults 里的 CONFIG_PM_ENABLE 和 CONFIG_FREERTOS_USE_TICKLESS_IDLE。 */
#include "esp32s3_key.h"
#include "esp32s3_power.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define EXAMPLE_WAKE_GPIO   0       /* 改成你的按键引脚（深度睡眠唤醒须为 GPIO0..21） */
#define PRESS_COUNT         3
#define LIGHT_SLEEP_US      (5ULL * 1000 * 1000)
#define DEEP_SLEEP_US       (10ULL * 1000 * 1000)

static const char *TAG = "example";
static const char *const s_causes[] = {"power on", "key", "timer", "other"};

static void wait_release(esp32s3_key_handle_t keys)
{
    while (esp32s3_key_read(keys)) vTaskDelay(pdMS_TO_TICKS(10));
    vTaskDelay(pdMS_TO_TICKS(30));      /* 简单去抖 */
}

void app_main(void)
{
    ESP_LOGI(TAG, "boot: woken by %s, flash %lu MB", s_causes[esp32s3_power_wake_cause()],
             (unsigned long)(esp32s3_power_flash_size() >> 20));

    /* 唤醒后 RTC 引脚要交还给数字 GPIO 才能读，esp32s3_key_new 会做这件事 */
    static const esp32s3_key_pin_t pins[] = {
        {.gpio = EXAMPLE_WAKE_GPIO, .active_level = 0, .internal_pull = true},
    };
    const esp32s3_key_config_t config = {.keys = pins, .count = 1};
    esp32s3_key_handle_t keys;
    ESP_ERROR_CHECK(esp32s3_key_new(&config, &keys));
    const uint64_t key_mask = esp32s3_key_gpio_mask(keys);

    /* 1. 自动浅睡 */
    ESP_ERROR_CHECK(esp32s3_power_light_sleep_wake_pins(key_mask, true));
    const esp32s3_power_pm_config_t pm = {.light_sleep = true};
    if (esp32s3_power_pm_configure(&pm) != ESP_OK) ESP_LOGW(TAG, "auto light sleep unavailable");
    for (int i = 1; i <= PRESS_COUNT; ++i) {
        ESP_LOGI(TAG, "idle, press the key (%d/%d)", i, PRESS_COUNT);
        esp32s3_key_wait_press(keys, -1);
        ESP_LOGI(TAG, "pressed");
        wait_release(keys);
    }

    /* 2. 手动浅睡：醒来后从这里继续 */
    ESP_LOGI(TAG, "manual light sleep for up to 5 s");
    vTaskDelay(pdMS_TO_TICKS(50));      /* 让日志输出完 */
    const esp32s3_wake_cause_t cause = esp32s3_power_light_sleep(LIGHT_SLEEP_US);
    ESP_LOGI(TAG, "light sleep woken by %s", s_causes[cause]);
    wait_release(keys);

    /* 3. 深度睡眠 */
    esp32s3_power_deep_sleep(key_mask, true, DEEP_SLEEP_US, "example");
}
