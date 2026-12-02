/*
 * ESP32-S3 GPIO 按键组（一组最多 ESP32S3_KEY_MAX 个键）。
 *
 *  - esp32s3_key_new() 按配置初始化引脚；位于 RTC 域的引脚先交还给数字 GPIO
 *    （深度睡眠唤醒后它们还处在 RTC 模式）；
 *  - esp32s3_key_read() 返回原始电平（未去抖），第 i 位为 1 表示第 i 个键按下；
 *  - esp32s3_key_wait_press() 用 GPIO 电平中断阻塞等待按下：没有键按住时扫描任务可以睡在这里，
 *    不再周期唤醒 CPU，系统能进入自动浅睡（见 esp32s3_power.h）；
 *  - esp32s3_key_debounce_*() 是与引脚无关的去抖器：连续 N 次采样都是新电平才确认变化，
 *    并记下电平开始变化的时刻（不含去抖等待），可用于任何周期采样的开关量。
 *
 * 线程安全：read 只读寄存器，可在任意任务调用；wait_press 和去抖器只应由一个任务使用。
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ESP32S3_KEY_MAX     8

typedef struct {
    int gpio;
    int active_level;       /* 按下时的电平 */
    bool internal_pull;     /* 打开内部上拉（低有效）或下拉（高有效） */
} esp32s3_key_pin_t;

typedef struct {
    const esp32s3_key_pin_t *keys;
    int count;
} esp32s3_key_config_t;

typedef struct esp32s3_key *esp32s3_key_handle_t;

esp_err_t esp32s3_key_new(const esp32s3_key_config_t *config, esp32s3_key_handle_t *out);
esp_err_t esp32s3_key_del(esp32s3_key_handle_t keys);

/* 原始按键位图，第 i 位对应配置表第 i 项 */
uint32_t esp32s3_key_read(esp32s3_key_handle_t keys);

/* 全部按键的 GPIO 位掩码（1ULL << gpio），用于深度睡眠 EXT1 唤醒 */
uint64_t esp32s3_key_gpio_mask(esp32s3_key_handle_t keys);

/* 阻塞等待任一键按下（原始电平，未去抖）。已有键按住时立即返回 true；超时返回 false。
 *  timeout_ms  < 0 表示一直等
 * 第一次调用时安装 GPIO 中断服务（已由别处安装则共用）。等待期间按键引脚的中断类型为
 * 按下电平触发，与 esp32s3_power_light_sleep_wake_pins() 的设置一致，两者可同时使用。 */
bool esp32s3_key_wait_press(esp32s3_key_handle_t keys, int timeout_ms);

/* ---------------- 去抖器（纯逻辑，与引脚无关）---------------- */

typedef struct {
    uint32_t stable;                        /* 已确认的电平位图 */
    uint8_t samples;                        /* 确认变化所需的连续采样次数 */
    uint8_t count[ESP32S3_KEY_MAX];
    int64_t change_us[ESP32S3_KEY_MAX];     /* 最近一次变化开始的时刻 */
} esp32s3_key_debounce_t;

/* initial 为起始的稳定状态；poll_ms 为采样周期，debounce_ms 为要求的稳定时长 */
void esp32s3_key_debounce_init(esp32s3_key_debounce_t *d, uint32_t initial, uint32_t poll_ms,
                               uint32_t debounce_ms);

/* 输入一次采样，返回本次确认发生变化的位（d->stable 已更新，变化时刻见 d->change_us） */
uint32_t esp32s3_key_debounce_update(esp32s3_key_debounce_t *d, uint32_t raw, int64_t now_us);

#ifdef __cplusplus
}
#endif
