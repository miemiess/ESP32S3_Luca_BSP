/*
 * MAX98357A I2S D 类功放（ESP32-S3 I2S 标准模式，ESP32-S3 为主机，16 位立体声帧）。
 *
 * 芯片：SD_MODE 决定声道和关断。接 GPIO 时驱动拉高使能、拉低关断；直连 VDD 时只能靠
 * 停止 I2S 时钟静音（没有时钟时芯片自动静音）。GAIN_SLOT 决定固定增益（3～15 dB）。
 * 驱动把单声道 PCM16 复制到左右声道，所以无论 SD_MODE 选哪个声道都能出声。
 *
 * 用法：start（可带第一段数据，避免开头的静音空隙）→ 反复 write → stop。
 * 没有新数据时 DMA 自动输出静音。同一个句柄只应由一个任务写入。
 */
#pragma once

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int i2s_port;
    int bclk_gpio;
    int lrclk_gpio;
    int din_gpio;
    int sd_mode_gpio;           /* 接 SD_MODE 的 GPIO；SD_MODE 直连电源时填 -1 */
    uint32_t sample_rate;       /* 例如 16000 */
    uint8_t volume;             /* 软件音量 0..100（%） */
    uint32_t frames_per_write;  /* 内部转换缓冲的帧数（也是 DMA 缓冲帧数），0 为 20 ms */
    uint32_t dma_desc_num;      /* 0 为 8 */
} max98357a_config_t;

typedef struct max98357a *max98357a_handle_t;

esp_err_t max98357a_new(const max98357a_config_t *config, max98357a_handle_t *out);
esp_err_t max98357a_del(max98357a_handle_t amp);

/* 使能功放并启动时钟。first 不为 NULL 时先把它装入 DMA 再启动（开头没有静音空隙） */
esp_err_t max98357a_start(max98357a_handle_t amp, const int16_t *first, size_t samples);

/* 写单声道 PCM16，阻塞到全部写入 DMA 或超时（每个内部块单独计时） */
esp_err_t max98357a_write(max98357a_handle_t amp, const int16_t *pcm, size_t samples,
                          uint32_t timeout_ms);

/* 停止时钟并关断功放（有 SD_MODE GPIO 时） */
esp_err_t max98357a_stop(max98357a_handle_t amp);

void max98357a_set_volume(max98357a_handle_t amp, uint8_t volume);

#ifdef __cplusplus
}
#endif
