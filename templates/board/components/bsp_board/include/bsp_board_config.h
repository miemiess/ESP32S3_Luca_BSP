/*
 * 板级配置：<板名 / 原理图版本>。本工程的引脚和电气参数只在这里定义。
 * 待实测的项目标【待实测】，确认后删除标记。
 */
#pragma once

#define BOARD_NAME                  "my-board-v1"

/* ---------------- 按键（低有效，内部上拉）---------------- */
#define BOARD_KEY1_GPIO             0
#define BOARD_KEY_ACTIVE_LEVEL      0

/* ---------------- 指示灯 ---------------- */
#define BOARD_STATUS_LED_GPIO       2
#define BOARD_STATUS_LED_ON_LEVEL   1

/* ---------------- RGB 灯（WS2812）---------------- */
#define BOARD_RGB_GPIO              48
#define BOARD_RGB_COUNT             1
#define BOARD_RGB_MAX_BRIGHTNESS    32      /* 【待实测】亮度上限 */
