/*
 * ESP32-S3 电池电压采样（ADC oneshot + 曲线拟合校准）。
 *
 * 每次读数采 samples 个样本，排序后两端各丢 1/4 求平均，再按分压比和偏移换算成电池电压。
 * 没有校准数据时 new 失败：不按理想的 满量程/4095 换算，那样误差可达几百 mV。
 * 只读电压，电量分级和告警由上层决定。
 *
 * 同一个 ADC 单元只能创建一次 oneshot 句柄：要和其他通道共用 ADC1 时，
 * 把已有的单元句柄填进 shared_unit。
 */
#pragma once

#include <stdint.h>
#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int gpio;                               /* 采样引脚（须为 ADC1 通道：GPIO1..10） */
    adc_atten_t atten;                      /* 衰减，1:2 分压的锂电池用 ADC_ATTEN_DB_12 */
    uint16_t divider_num;                   /* Vbat = Vadc × num / den + offset */
    uint16_t divider_den;
    int16_t offset_mv;                      /* 用万用表对比后修正 */
    uint8_t samples;                        /* 每次读数的样本数，0 为 16 */
    adc_oneshot_unit_handle_t shared_unit;  /* 已有的 ADC1 句柄，NULL 时由驱动创建 */
} esp32s3_adc_battery_config_t;

typedef struct esp32s3_adc_battery *esp32s3_adc_battery_handle_t;

esp_err_t esp32s3_adc_battery_new(const esp32s3_adc_battery_config_t *config,
                                  esp32s3_adc_battery_handle_t *out);
esp_err_t esp32s3_adc_battery_del(esp32s3_adc_battery_handle_t battery);

/* 读一次电池电压（mV），耗时约 samples × 2 ms */
esp_err_t esp32s3_adc_battery_read_mv(esp32s3_adc_battery_handle_t battery, uint32_t *mv);

#ifdef __cplusplus
}
#endif
