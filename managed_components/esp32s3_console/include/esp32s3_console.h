/*
 * ESP32-S3 USB Serial/JTAG 调试控制台（原生 USB，Type-C 直连，不需要 USB 转串口芯片）。
 *
 * 两种用法：
 *  1. 只要按行读：esp32s3_console_init() 后在自己的任务里循环 esp32s3_console_read_line()；
 *  2. 命令表：esp32s3_console_start() 传入命令表，驱动创建一个任务读行、按空格拆参数、
 *     查表调用对应函数；内置 help 命令列出全部命令。
 *
 * 安装驱动后日志输出也改走驱动，避免驱动和直写寄存器两条路径抢同一个 FIFO；
 * 电脑没在读时日志最多等 50 ms 就丢弃，不会卡住业务。
 * 命令函数运行在控制台任务里，耗时操作应投递给业务任务去做。
 */
#pragma once

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ESP32S3_CONSOLE_MAX_ARGS    8

/* argv[0] 为命令名本身。返回值目前只用于日志（非 0 打印一条告警） */
typedef int (*esp32s3_console_fn_t)(int argc, char **argv);

typedef struct {
    const char *name;
    const char *help;           /* 一行说明，help 命令里显示 */
    esp32s3_console_fn_t fn;
} esp32s3_console_cmd_t;

typedef struct {
    const esp32s3_console_cmd_t *commands;  /* 须长期有效（通常是 static const 数组） */
    size_t command_count;
    uint32_t task_stack;        /* 字节，0 为 3072 */
    uint32_t task_priority;     /* 0 为 2 */
    size_t line_max;            /* 一行最多字符数，0 为 64 */
} esp32s3_console_config_t;

/* 只安装 USB Serial/JTAG 驱动（重复调用直接返回 ESP_OK） */
esp_err_t esp32s3_console_init(void);

/* 阻塞读一行（回车或换行结束，不含行尾），超长部分丢弃。返回行长度 */
size_t esp32s3_console_read_line(char *line, size_t max);

/* 安装驱动并启动命令任务 */
esp_err_t esp32s3_console_start(const esp32s3_console_config_t *config);

#ifdef __cplusplus
}
#endif
