/*
 * ESP32-S3 电源管理：深度睡眠与唤醒、重启、Flash 容量查询（芯片级功能，没有句柄）。
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ESP32S3_WAKE_POWER_ON = 0,  /* 上电、复位、烧录后：不是从深度睡眠唤醒 */
    ESP32S3_WAKE_PIN,           /* EXT0 / EXT1 引脚 */
    ESP32S3_WAKE_TIMER,
    ESP32S3_WAKE_OTHER,         /* 触摸、ULP 等 */
} esp32s3_wake_cause_t;

esp32s3_wake_cause_t esp32s3_power_wake_cause(void);

/* EXT1 唤醒时触发唤醒的引脚位图（1ULL << gpio），其他情况为 0 */
uint64_t esp32s3_power_wake_pins(void);

/* 进入深度睡眠（唤醒后芯片重新启动）。不返回。
 *  pin_mask  任一引脚到达唤醒电平即唤醒，须为 RTC GPIO（GPIO0..21）；0 表示不用引脚唤醒
 *  wake_low  true：低电平唤醒，睡眠期间用 RTC 上拉保持高电平；false：相反
 *  timer_us  定时唤醒，0 表示不用
 * 调用前应先关灯、停外设，并等唤醒键松开，否则会立刻被唤醒。 */
void esp32s3_power_deep_sleep(uint64_t pin_mask, bool wake_low, uint64_t timer_us,
                              const char *reason) __attribute__((noreturn));

/* 软件重启（先等 50 ms 让日志输出完）。不返回 */
void esp32s3_power_restart(void) __attribute__((noreturn));

/* 芯片实际连接的 Flash 容量（字节），读取失败返回 0 */
uint32_t esp32s3_power_flash_size(void);

#ifdef __cplusplus
}
#endif
