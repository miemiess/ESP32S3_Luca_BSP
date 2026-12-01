/*
 * WS2812 / WS2812B 可寻址 RGB 灯（单线 800 kHz，ESP32-S3 RMT 发送）。
 *
 *  - 颜色用 0..255 的逻辑亮度给出，驱动按 max_brightness 缩放后再发送，
 *    上层不必关心灯珠实际的亮度上限（也用于限制电流）；
 *  - set_pixel / fill 只改缓冲区，refresh 才发送；refresh 等发送完成才返回；
 *  - ws2812_show() 是单颗灯的便捷函数：颜色与上次相同时不重发；
 *  - 同一个句柄只应由一个任务操作（通常是灯效任务）。
 *
 * 硬件提示：WS2812 用 5 V 供电时，数据高电平阈值约 3.5 V，3.3 V 直连在临界上，
 * 偶发颜色错乱时考虑加电平转换。
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    WS2812_ORDER_GRB = 0,       /* WS2812 / WS2812B 常见 */
    WS2812_ORDER_RGB,
} ws2812_order_t;

typedef struct {
    int gpio;
    uint32_t led_count;         /* 串联的灯珠数，至少 1 */
    ws2812_order_t order;
    uint8_t max_brightness;     /* 逻辑亮度 255 对应的实际值，0 表示不限制（255） */
    uint32_t resolution_hz;     /* RMT 计数频率，0 为默认 10 MHz */
} ws2812_config_t;

typedef struct ws2812 *ws2812_handle_t;

esp_err_t ws2812_new(const ws2812_config_t *config, ws2812_handle_t *out);
esp_err_t ws2812_del(ws2812_handle_t strip);    /* 先熄灭全部灯珠 */

esp_err_t ws2812_set_pixel(ws2812_handle_t strip, uint32_t index, uint8_t r, uint8_t g,
                           uint8_t b);
void ws2812_fill(ws2812_handle_t strip, uint8_t r, uint8_t g, uint8_t b);
esp_err_t ws2812_refresh(ws2812_handle_t strip);

/* 全部灯珠设为同一颜色并发送；与上次 show 的颜色相同时直接返回 */
esp_err_t ws2812_show(ws2812_handle_t strip, uint8_t r, uint8_t g, uint8_t b);

#ifdef __cplusplus
}
#endif
