/* esp32s3_led 例程：指示灯 1 Hz 闪烁 */
#include "esp32s3_led.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define EXAMPLE_LED_GPIO    2       /* 改成你的指示灯引脚 */
#define EXAMPLE_LED_ON      1       /* 点亮电平 */

void app_main(void)
{
    const esp32s3_led_config_t config = {.gpio = EXAMPLE_LED_GPIO, .on_level = EXAMPLE_LED_ON};
    esp32s3_led_handle_t led;
    ESP_ERROR_CHECK(esp32s3_led_new(&config, &led));
    ESP_LOGI("example", "blinking GPIO%d", EXAMPLE_LED_GPIO);
    for (;;) {
        esp32s3_led_toggle(led);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
