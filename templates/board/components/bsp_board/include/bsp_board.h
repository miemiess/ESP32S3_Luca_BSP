/*
 * 板级入口：业务代码只 include 这个文件。bsp_board_init() 按 bsp_board_config.h 创建全部设备，
 * 之后用 bsp_board() 拿到各设备的句柄，再调用 ESP32S3_Luca_BSP 各组件的函数。
 */
#pragma once

#include "bsp_board_config.h"
#include "esp32s3_key.h"
#include "esp32s3_led.h"
#include "esp_err.h"
#include "ws2812.h"

/* bsp_board_t.keys 读出的位序号 */
typedef enum {
    BOARD_KEY1 = 0,
    BOARD_KEY_COUNT,
} board_key_t;

typedef struct {
    esp32s3_key_handle_t keys;
    esp32s3_led_handle_t status_led;
    ws2812_handle_t rgb;            /* 初始化失败时为 NULL，其余功能照常 */
} bsp_board_t;

esp_err_t bsp_board_init(void);

const bsp_board_t *bsp_board(void);
