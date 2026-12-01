/*
 * ICS-43434 I2S 数字 MEMS 麦克风（ESP32-S3 I2S 标准模式，ESP32-S3 为主机）。
 *
 * 芯片：24 位数据，占 64 SCK 帧中的 32 位时隙；L/R 脚接地为左声道、接 VDD 为右声道。
 * SCK 下限约 1.0 MHz（以数据手册为准），16 kHz × 64 = 1.024 MHz 刚好在下限附近；
 * 不出数据或底噪大时把 decimation 设为 2 或 3（麦克风跑 32/48 kHz，读取时求平均抽取）。
 *
 * 驱动按 16 位数据、32 位时隙配置 I2S，只取每个时隙的高 16 位，输出单声道 PCM16：
 * ics43434_read() 返回 sample_rate 下的样本（已抽取、已乘 gain 并饱和）。
 * DMA 接收队列溢出（读取不及时、丢样）会被记录，start 时清零。
 * 同一个句柄只应由一个任务读取。
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ICS43434_CHANNEL_LEFT = 0,      /* L/R 接 GND */
    ICS43434_CHANNEL_RIGHT = 1,     /* L/R 接 VDD */
} ics43434_channel_t;

typedef struct {
    int i2s_port;
    int sck_gpio;               /* BCLK */
    int ws_gpio;                /* LRCLK */
    int sd_gpio;                /* 数据输入 */
    ics43434_channel_t channel;
    uint32_t sample_rate;       /* 输出采样率，例如 16000 */
    uint8_t decimation;         /* 麦克风实际采样率 = sample_rate × decimation；0 视为 1 */
    uint8_t gain;               /* 数字增益（倍），0 视为 1；过大会削顶 */
    uint32_t frames_per_read;   /* 每次读取的输出样本数（也决定 DMA 缓冲），0 为 20 ms */
    uint32_t dma_desc_num;      /* 0 为 8 */
} ics43434_config_t;

typedef struct ics43434 *ics43434_handle_t;

esp_err_t ics43434_new(const ics43434_config_t *config, ics43434_handle_t *out);
esp_err_t ics43434_del(ics43434_handle_t mic);

/* 开始 / 停止采集（停止后 SCK 也停止）。启动后约 100 ms 内的数据不稳定，建议丢弃 */
esp_err_t ics43434_start(ics43434_handle_t mic);
esp_err_t ics43434_stop(ics43434_handle_t mic);

/* 读取至多 max_samples 个单声道样本（每次最多 frames_per_read 个），阻塞至多 timeout_ms */
esp_err_t ics43434_read(ics43434_handle_t mic, int16_t *pcm, size_t max_samples, size_t *got,
                        uint32_t timeout_ms);

/* 自上次 start 以来是否发生过 DMA 溢出（丢样） */
bool ics43434_overflowed(ics43434_handle_t mic);

#ifdef __cplusplus
}
#endif
