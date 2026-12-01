#include "ws2812.h"

#include <stdlib.h>
#include "driver/rmt_tx.h"

#define DEFAULT_RESOLUTION_HZ   (10 * 1000 * 1000)
#define TX_WAIT_MS              100

struct ws2812 {
    rmt_channel_handle_t channel;
    rmt_encoder_handle_t encoder;
    bool enabled;
    ws2812_order_t order;
    uint8_t max_brightness;
    uint32_t led_count;
    uint32_t last_show;         /* 上次 show 的 0xRRGGBB，UINT32_MAX 表示未知 */
    uint8_t pixels[];           /* 已按顺序和亮度换算好的发送数据，3 字节/颗 */
};

static void release(struct ws2812 *strip)
{
    if (strip->encoder) rmt_del_encoder(strip->encoder);
    if (strip->enabled) rmt_disable(strip->channel);
    if (strip->channel) rmt_del_channel(strip->channel);
    free(strip);
}

esp_err_t ws2812_new(const ws2812_config_t *config, ws2812_handle_t *out)
{
    if (!config || !out || config->led_count == 0) return ESP_ERR_INVALID_ARG;
    struct ws2812 *strip = calloc(1, sizeof(*strip) + config->led_count * 3);
    if (!strip) return ESP_ERR_NO_MEM;
    strip->order = config->order;
    strip->max_brightness = config->max_brightness ? config->max_brightness : 255;
    strip->led_count = config->led_count;
    strip->last_show = UINT32_MAX;
    const uint32_t resolution = config->resolution_hz ? config->resolution_hz
                                                      : DEFAULT_RESOLUTION_HZ;

    const rmt_tx_channel_config_t channel_config = {
        .gpio_num = config->gpio,
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = resolution,
        .mem_block_symbols = 48,
        .trans_queue_depth = 2,
    };
    esp_err_t ret = rmt_new_tx_channel(&channel_config, &strip->channel);

    /* 时序：0 = 0.3 us 高 + 0.9 us 低，1 = 0.9 us 高 + 0.3 us 低；>50 us 低电平锁存 */
    const uint32_t tick_ns = 1000000000u / resolution;
    const rmt_bytes_encoder_config_t encoder_config = {
        .bit0 = {.level0 = 1, .duration0 = 300 / tick_ns, .level1 = 0, .duration1 = 900 / tick_ns},
        .bit1 = {.level0 = 1, .duration0 = 900 / tick_ns, .level1 = 0, .duration1 = 300 / tick_ns},
        .flags.msb_first = 1,
    };
    if (ret == ESP_OK) ret = rmt_new_bytes_encoder(&encoder_config, &strip->encoder);
    if (ret == ESP_OK) ret = rmt_enable(strip->channel);
    strip->enabled = (ret == ESP_OK);
    if (ret == ESP_OK) ret = ws2812_refresh(strip);     /* 上电后灯珠状态未知，先熄灭 */
    if (ret != ESP_OK) {
        release(strip);
        return ret;
    }
    *out = strip;
    return ESP_OK;
}

esp_err_t ws2812_del(ws2812_handle_t strip)
{
    if (!strip) return ESP_ERR_INVALID_ARG;
    ws2812_fill(strip, 0, 0, 0);
    ws2812_refresh(strip);
    release(strip);
    return ESP_OK;
}

esp_err_t ws2812_set_pixel(ws2812_handle_t strip, uint32_t index, uint8_t r, uint8_t g,
                           uint8_t b)
{
    if (index >= strip->led_count) return ESP_ERR_INVALID_ARG;
    const uint8_t max = strip->max_brightness;
    const uint8_t rr = (uint8_t)(r * max / 255);
    const uint8_t gg = (uint8_t)(g * max / 255);
    const uint8_t bb = (uint8_t)(b * max / 255);
    uint8_t *p = &strip->pixels[index * 3];
    if (strip->order == WS2812_ORDER_GRB) {
        p[0] = gg; p[1] = rr; p[2] = bb;
    } else {
        p[0] = rr; p[1] = gg; p[2] = bb;
    }
    strip->last_show = UINT32_MAX;
    return ESP_OK;
}

void ws2812_fill(ws2812_handle_t strip, uint8_t r, uint8_t g, uint8_t b)
{
    for (uint32_t i = 0; i < strip->led_count; ++i) ws2812_set_pixel(strip, i, r, g, b);
}

esp_err_t ws2812_refresh(ws2812_handle_t strip)
{
    const rmt_transmit_config_t tx_config = {.loop_count = 0};
    esp_err_t ret = rmt_transmit(strip->channel, strip->encoder, strip->pixels,
                                 strip->led_count * 3, &tx_config);
    if (ret == ESP_OK) ret = rmt_tx_wait_all_done(strip->channel, TX_WAIT_MS);
    return ret;
}

esp_err_t ws2812_show(ws2812_handle_t strip, uint8_t r, uint8_t g, uint8_t b)
{
    const uint32_t color = ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
    if (color == strip->last_show) return ESP_OK;
    ws2812_fill(strip, r, g, b);
    esp_err_t ret = ws2812_refresh(strip);
    if (ret == ESP_OK) strip->last_show = color;
    return ret;
}
