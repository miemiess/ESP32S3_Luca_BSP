/* esp32s3_key 例程：10 ms 扫描 + 30 ms 去抖，打印按下 / 松开。默认用开发板的 BOOT 键（GPIO0）。
 * 全部松开后改用 esp32s3_key_wait_press() 中断等待，空闲时不再每 10 ms 唤醒 CPU（低功耗写法） */
#include "bsp_common.h"
#include "esp32s3_key.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define EXAMPLE_KEY_GPIO    0       /* 改成你的按键引脚 */
#define POLL_MS             10
#define DEBOUNCE_MS         30

static const char *TAG = "example";

void app_main(void)
{
    static const esp32s3_key_pin_t pins[] = {
        {.gpio = EXAMPLE_KEY_GPIO, .active_level = 0, .internal_pull = true},
    };
    const esp32s3_key_config_t config = {.keys = pins, .count = BSP_ARRAY_SIZE(pins)};
    esp32s3_key_handle_t keys;
    ESP_ERROR_CHECK(esp32s3_key_new(&config, &keys));

    esp32s3_key_debounce_t debounce;
    esp32s3_key_debounce_init(&debounce, esp32s3_key_read(keys), POLL_MS, DEBOUNCE_MS);
    ESP_LOGI(TAG, "press the key on GPIO%d", EXAMPLE_KEY_GPIO);

    TickType_t wake = xTaskGetTickCount();
    for (;;) {
        /* 去抖后全部松开、也没有正在确认的变化：睡在中断上，直到有键按下 */
        if (debounce.stable == 0 && esp32s3_key_read(keys) == 0) {
            esp32s3_key_wait_press(keys, -1);
            wake = xTaskGetTickCount();
        }
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(POLL_MS));
        const uint32_t changed =
            esp32s3_key_debounce_update(&debounce, esp32s3_key_read(keys), bsp_time_us());
        for (int i = 0; i < config.count; ++i) {
            if (!(changed & BSP_BIT(i))) continue;
            ESP_LOGI(TAG, "key %d %s at %lld us", i,
                     (debounce.stable & BSP_BIT(i)) ? "pressed" : "released",
                     (long long)debounce.change_us[i]);
        }
    }
}
