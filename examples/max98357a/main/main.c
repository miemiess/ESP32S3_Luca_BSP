/* max98357a 例程：播放 1 kHz 正弦波 1 秒、停 1 秒，循环 */
#include <math.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "max98357a.h"

/* 引脚按你的接线修改（这里是 LuckyLink 产品板的接法，SD_MODE 直连 3.3 V） */
#define EXAMPLE_I2S_PORT        1
#define EXAMPLE_BCLK_GPIO       15
#define EXAMPLE_LRCLK_GPIO      16
#define EXAMPLE_DIN_GPIO        7
#define EXAMPLE_SD_MODE_GPIO    -1
#define SAMPLE_RATE             16000
#define TONE_HZ                 1000

void app_main(void)
{
    const max98357a_config_t config = {
        .i2s_port = EXAMPLE_I2S_PORT,
        .bclk_gpio = EXAMPLE_BCLK_GPIO,
        .lrclk_gpio = EXAMPLE_LRCLK_GPIO,
        .din_gpio = EXAMPLE_DIN_GPIO,
        .sd_mode_gpio = EXAMPLE_SD_MODE_GPIO,
        .sample_rate = SAMPLE_RATE,
        .volume = 30,
    };
    max98357a_handle_t amp;
    ESP_ERROR_CHECK(max98357a_new(&config, &amp));

    /* 一个周期正好 16 个样本，循环写即为连续正弦波 */
    static int16_t period[SAMPLE_RATE / TONE_HZ];
    for (int i = 0; i < SAMPLE_RATE / TONE_HZ; ++i) {
        period[i] = (int16_t)(12000 * sinf(2.0f * (float)M_PI * i * TONE_HZ / SAMPLE_RATE));
    }
    const size_t n = sizeof(period) / sizeof(period[0]);

    for (;;) {
        ESP_LOGI("example", "tone %d Hz", TONE_HZ);
        ESP_ERROR_CHECK(max98357a_start(amp, period, n));
        for (int i = 1; i < TONE_HZ; ++i) max98357a_write(amp, period, n, 500);
        vTaskDelay(pdMS_TO_TICKS(100));     /* 等 DMA 里的最后一段放完 */
        max98357a_stop(amp);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
