/* bsp_common 例程：CRC32 自检、颜色函数、PCM 处理，不需要外接硬件 */
#include <stdio.h>
#include "bsp_common.h"
#include "esp_log.h"

static const char *TAG = "example";

void app_main(void)
{
    const uint32_t crc = bsp_crc32(0, "123456789", 9);
    ESP_LOGI(TAG, "crc32(\"123456789\") = 0x%08lx (%s)", (unsigned long)crc,
             crc == 0xCBF43926 ? "OK" : "FAIL");

    for (uint32_t t = 0; t <= 2000; t += 500) {
        uint8_t r, g, b;
        bsp_color_rainbow(t, 2000, &r, &g, &b);
        ESP_LOGI(TAG, "t=%4lu ms  rainbow=(%3u,%3u,%3u)  breath=%3u  blink=%d", (unsigned long)t,
                 r, g, b, bsp_color_breath(t, 2000, 24, 1), bsp_color_blink(t, 250));
    }

    /* 立体声 [L,R] 取左声道、2 倍抽取、增益 4 */
    const int16_t stereo[8] = {100, -1, 300, -1, 20000, -1, 20000, -1};
    int16_t mono[2];
    const size_t n = bsp_pcm_stereo_to_mono(stereo, 4, 0, 2, 4, mono);
    ESP_LOGI(TAG, "pcm: %u samples -> %d %d (second one saturated)", (unsigned)n, mono[0], mono[1]);
    ESP_LOGI(TAG, "uptime %lu ms", (unsigned long)bsp_time_ms());
}
