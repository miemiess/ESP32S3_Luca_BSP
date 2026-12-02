/* esp32s3_adc_battery 例程：每秒打印一次电池电压（1:2 分压接到 GPIO1） */
#include "esp32s3_adc_battery.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define EXAMPLE_ADC_GPIO    1       /* ADC1_CH0；改成你的分压采样点 */

void app_main(void)
{
    const esp32s3_adc_battery_config_t config = {
        .gpio = EXAMPLE_ADC_GPIO,
        .atten = ADC_ATTEN_DB_12,
        .divider_num = 2,           /* 100k / 100k 分压 */
        .divider_den = 1,
    };
    esp32s3_adc_battery_handle_t battery;
    ESP_ERROR_CHECK(esp32s3_adc_battery_new(&config, &battery));
    for (;;) {
        uint32_t mv = 0;
        if (esp32s3_adc_battery_read_mv(battery, &mv) == ESP_OK) {
            ESP_LOGI("example", "battery %lu mV", (unsigned long)mv);
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
