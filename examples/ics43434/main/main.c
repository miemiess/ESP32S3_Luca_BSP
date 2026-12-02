/* ics43434 例程：16 kHz 采集，每 0.5 秒打印一次音量（RMS / 峰值），对着麦克风说话数值应明显变大 */
#include <math.h>
#include <stdlib.h>
#include "esp_log.h"
#include "ics43434.h"

/* 引脚按你的接线修改（这里是 LuckyLink 产品板的接法） */
#define EXAMPLE_I2S_PORT    0
#define EXAMPLE_SCK_GPIO    5
#define EXAMPLE_WS_GPIO     4
#define EXAMPLE_SD_GPIO     6
#define SAMPLE_RATE         16000
#define DISCARD_MS          100     /* 启动后的不稳定段 */

static const char *TAG = "example";

void app_main(void)
{
    const ics43434_config_t config = {
        .i2s_port = EXAMPLE_I2S_PORT,
        .sck_gpio = EXAMPLE_SCK_GPIO,
        .ws_gpio = EXAMPLE_WS_GPIO,
        .sd_gpio = EXAMPLE_SD_GPIO,
        .channel = ICS43434_CHANNEL_LEFT,
        .sample_rate = SAMPLE_RATE,
        .gain = 4,
    };
    ics43434_handle_t mic;
    ESP_ERROR_CHECK(ics43434_new(&config, &mic));
    ESP_ERROR_CHECK(ics43434_start(mic));

    static int16_t pcm[SAMPLE_RATE / 50];      /* 20 ms */
    size_t got = 0;
    for (int ms = 0; ms < DISCARD_MS; ms += 20) {
        ics43434_read(mic, pcm, sizeof(pcm) / sizeof(pcm[0]), &got, 200);
    }

    for (;;) {
        double sum = 0;
        int peak = 0;
        size_t total = 0;
        while (total < SAMPLE_RATE / 2) {
            if (ics43434_read(mic, pcm, sizeof(pcm) / sizeof(pcm[0]), &got, 200) != ESP_OK) break;
            for (size_t i = 0; i < got; ++i) {
                sum += (double)pcm[i] * pcm[i];
                if (abs(pcm[i]) > peak) peak = abs(pcm[i]);
            }
            total += got;
        }
        ESP_LOGI(TAG, "rms %5.0f  peak %5d%s", total ? sqrt(sum / total) : 0.0, peak,
                 ics43434_overflowed(mic) ? "  (overflow!)" : "");
    }
}
