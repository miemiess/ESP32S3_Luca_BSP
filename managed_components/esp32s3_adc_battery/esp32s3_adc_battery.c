#include "esp32s3_adc_battery.h"

#include <stdbool.h>
#include <stdlib.h>
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define DEFAULT_SAMPLES     16
#define MAX_SAMPLES         64
#define SAMPLE_GAP_MS       2

struct esp32s3_adc_battery {
    adc_oneshot_unit_handle_t unit;
    bool own_unit;
    adc_cali_handle_t cali;
    adc_channel_t channel;
    uint16_t divider_num;
    uint16_t divider_den;
    int16_t offset_mv;
    uint8_t samples;
};

static void release(struct esp32s3_adc_battery *battery)
{
    if (battery->cali) adc_cali_delete_scheme_curve_fitting(battery->cali);
    if (battery->own_unit && battery->unit) adc_oneshot_del_unit(battery->unit);
    free(battery);
}

static int compare_int(const void *a, const void *b)
{
    return *(const int *)a - *(const int *)b;
}

esp_err_t esp32s3_adc_battery_new(const esp32s3_adc_battery_config_t *config,
                                  esp32s3_adc_battery_handle_t *out)
{
    if (!config || !out || config->divider_den == 0 || config->samples > MAX_SAMPLES) {
        return ESP_ERR_INVALID_ARG;
    }
    adc_unit_t unit_id;
    adc_channel_t channel;
    esp_err_t ret = adc_oneshot_io_to_channel(config->gpio, &unit_id, &channel);
    if (ret != ESP_OK) return ret;
    if (unit_id != ADC_UNIT_1) return ESP_ERR_NOT_SUPPORTED;    /* ADC2 与 Wi-Fi 冲突 */

    struct esp32s3_adc_battery *battery = calloc(1, sizeof(*battery));
    if (!battery) return ESP_ERR_NO_MEM;
    battery->channel = channel;
    battery->divider_num = config->divider_num;
    battery->divider_den = config->divider_den;
    battery->offset_mv = config->offset_mv;
    battery->samples = config->samples ? config->samples : DEFAULT_SAMPLES;

    if (config->shared_unit) {
        battery->unit = config->shared_unit;
    } else {
        const adc_oneshot_unit_init_cfg_t unit_config = {.unit_id = ADC_UNIT_1};
        ret = adc_oneshot_new_unit(&unit_config, &battery->unit);
        battery->own_unit = (ret == ESP_OK);
    }
    const adc_oneshot_chan_cfg_t channel_config = {
        .atten = config->atten,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    if (ret == ESP_OK) ret = adc_oneshot_config_channel(battery->unit, channel, &channel_config);
    const adc_cali_curve_fitting_config_t cali_config = {
        .unit_id = ADC_UNIT_1,
        .chan = channel,
        .atten = config->atten,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    if (ret == ESP_OK) ret = adc_cali_create_scheme_curve_fitting(&cali_config, &battery->cali);
    if (ret != ESP_OK) {
        release(battery);
        return ret;
    }
    *out = battery;
    return ESP_OK;
}

esp_err_t esp32s3_adc_battery_del(esp32s3_adc_battery_handle_t battery)
{
    if (!battery) return ESP_ERR_INVALID_ARG;
    release(battery);
    return ESP_OK;
}

esp_err_t esp32s3_adc_battery_read_mv(esp32s3_adc_battery_handle_t battery, uint32_t *mv)
{
    int samples[MAX_SAMPLES];
    const int count = battery->samples;
    for (int i = 0; i < count; ++i) {
        int raw = 0;
        esp_err_t ret = adc_oneshot_read(battery->unit, battery->channel, &raw);
        if (ret == ESP_OK) ret = adc_cali_raw_to_voltage(battery->cali, raw, &samples[i]);
        if (ret != ESP_OK) return ret;
        vTaskDelay(pdMS_TO_TICKS(SAMPLE_GAP_MS));
    }
    /* 截尾平均：去掉两端各 1/4，抑制偶发的尖峰 */
    qsort(samples, count, sizeof(samples[0]), compare_int);
    const int trim = count / 4;
    int sum = 0;
    for (int i = trim; i < count - trim; ++i) sum += samples[i];
    const int adc_mv = sum / (count - 2 * trim);
    const int battery_mv =
        adc_mv * battery->divider_num / battery->divider_den + battery->offset_mv;
    *mv = battery_mv > 0 ? (uint32_t)battery_mv : 0;
    return ESP_OK;
}
