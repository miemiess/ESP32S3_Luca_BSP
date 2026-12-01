/*
 * ESP32-S3 GPIO 单色指示灯。初始化时先写熄灭电平再切换为输出，上电过程中不会闪一下。
 * 所有函数可在任意任务调用。
 */
#pragma once

#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int gpio;
    int on_level;       /* 点亮时的电平 */
} esp32s3_led_config_t;

typedef struct esp32s3_led *esp32s3_led_handle_t;

esp_err_t esp32s3_led_new(const esp32s3_led_config_t *config, esp32s3_led_handle_t *out);
esp_err_t esp32s3_led_del(esp32s3_led_handle_t led);

void esp32s3_led_set(esp32s3_led_handle_t led, bool on);
void esp32s3_led_toggle(esp32s3_led_handle_t led);
bool esp32s3_led_is_on(esp32s3_led_handle_t led);

#ifdef __cplusplus
}
#endif
