/* ws2812 例程：彩虹色循环。默认 GPIO48 是 ESP32-S3-DevKitC-1 v1.0 的板载 RGB 灯（v1.1 为 GPIO38） */
#include "bsp_common.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "ws2812.h"

#define EXAMPLE_RGB_GPIO    48
#define EXAMPLE_LED_COUNT   1
#define FRAME_MS            20

void app_main(void)
{
    const ws2812_config_t config = {
        .gpio = EXAMPLE_RGB_GPIO,
        .led_count = EXAMPLE_LED_COUNT,
        .order = WS2812_ORDER_GRB,
        .max_brightness = 32,       /* 限制亮度，板载灯全亮很刺眼 */
    };
    ws2812_handle_t strip;
    ESP_ERROR_CHECK(ws2812_new(&config, &strip));
    ESP_LOGI("example", "rainbow on GPIO%d", EXAMPLE_RGB_GPIO);

    TickType_t wake = xTaskGetTickCount();
    for (;;) {
        const uint32_t now = bsp_time_ms();
        for (uint32_t i = 0; i < EXAMPLE_LED_COUNT; ++i) {
            uint8_t r, g, b;
            /* 每颗灯在色环上错开一点，串联灯带会呈现流动效果 */
            bsp_color_rainbow(now + i * 3000 / EXAMPLE_LED_COUNT, 3000, &r, &g, &b);
            ws2812_set_pixel(strip, i, r, g, b);
        }
        ws2812_refresh(strip);
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(FRAME_MS));
    }
}
