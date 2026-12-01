#include "ics43434.h"

#include <stdlib.h>
#include "driver/i2s_std.h"
#include "esp_attr.h"

#define DEFAULT_DMA_DESC    8

struct ics43434 {
    i2s_chan_handle_t rx;
    bool enabled;
    volatile bool overflow;
    uint8_t channel;
    uint8_t decimation;
    uint8_t gain;
    uint32_t frames_per_read;
    int16_t stereo[];           /* frames_per_read × decimation 个立体声帧 */
};

static bool IRAM_ATTR on_overflow(i2s_chan_handle_t handle, i2s_event_data_t *event, void *ctx)
{
    ((struct ics43434 *)ctx)->overflow = true;
    return false;
}

static void release(struct ics43434 *mic)
{
    if (mic->enabled) i2s_channel_disable(mic->rx);
    if (mic->rx) i2s_del_channel(mic->rx);
    free(mic);
}

esp_err_t ics43434_new(const ics43434_config_t *config, ics43434_handle_t *out)
{
    if (!config || !out || config->sample_rate == 0) return ESP_ERR_INVALID_ARG;
    const uint8_t decimation = config->decimation ? config->decimation : 1;
    const uint32_t frames =
        config->frames_per_read ? config->frames_per_read : config->sample_rate / 50;
    struct ics43434 *mic =
        calloc(1, sizeof(*mic) + (size_t)frames * decimation * 2 * sizeof(int16_t));
    if (!mic) return ESP_ERR_NO_MEM;
    mic->channel = config->channel == ICS43434_CHANNEL_RIGHT;
    mic->decimation = decimation;
    mic->gain = config->gain ? config->gain : 1;
    mic->frames_per_read = frames;

    i2s_chan_config_t chan = I2S_CHANNEL_DEFAULT_CONFIG(config->i2s_port, I2S_ROLE_MASTER);
    chan.dma_desc_num = config->dma_desc_num ? config->dma_desc_num : DEFAULT_DMA_DESC;
    chan.dma_frame_num = frames * decimation;
    esp_err_t ret = i2s_new_channel(&chan, NULL, &mic->rx);

    i2s_std_config_t std = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(config->sample_rate * decimation),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,
                                                        I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = config->sck_gpio,
            .ws = config->ws_gpio,
            .dout = I2S_GPIO_UNUSED,
            .din = config->sd_gpio,
        },
    };
    std.slot_cfg.slot_bit_width = I2S_SLOT_BIT_WIDTH_32BIT;   /* 24 位数据占 32 位时隙 */
    if (ret == ESP_OK) ret = i2s_channel_init_std_mode(mic->rx, &std);
    const i2s_event_callbacks_t callbacks = {.on_recv_q_ovf = on_overflow};
    if (ret == ESP_OK) ret = i2s_channel_register_event_callback(mic->rx, &callbacks, mic);
    if (ret != ESP_OK) {
        release(mic);
        return ret;
    }
    *out = mic;
    return ESP_OK;
}

esp_err_t ics43434_del(ics43434_handle_t mic)
{
    if (!mic) return ESP_ERR_INVALID_ARG;
    release(mic);
    return ESP_OK;
}

esp_err_t ics43434_start(ics43434_handle_t mic)
{
    if (mic->enabled) return ESP_OK;
    mic->overflow = false;
    esp_err_t ret = i2s_channel_enable(mic->rx);
    mic->enabled = (ret == ESP_OK);
    return ret;
}

esp_err_t ics43434_stop(ics43434_handle_t mic)
{
    if (!mic->enabled) return ESP_OK;
    mic->enabled = false;
    return i2s_channel_disable(mic->rx);
}

esp_err_t ics43434_read(ics43434_handle_t mic, int16_t *pcm, size_t max_samples, size_t *got,
                        uint32_t timeout_ms)
{
    *got = 0;
    if (!mic->enabled) return ESP_ERR_INVALID_STATE;
    size_t samples = max_samples < mic->frames_per_read ? max_samples : mic->frames_per_read;
    size_t bytes = 0;
    esp_err_t ret = i2s_channel_read(mic->rx, mic->stereo,
                                     samples * mic->decimation * 2 * sizeof(int16_t), &bytes,
                                     timeout_ms);
    if (ret != ESP_OK) return ret;

    /* 取所选声道，每 decimation 帧求平均，再乘增益并饱和 */
    samples = bytes / (2 * sizeof(int16_t)) / mic->decimation;
    for (size_t i = 0; i < samples; ++i) {
        int32_t sum = 0;
        for (unsigned k = 0; k < mic->decimation; ++k) {
            sum += mic->stereo[(i * mic->decimation + k) * 2 + mic->channel];
        }
        const int32_t value = sum * mic->gain / mic->decimation;
        pcm[i] = value > INT16_MAX ? INT16_MAX : value < INT16_MIN ? INT16_MIN : (int16_t)value;
    }
    *got = samples;
    return ESP_OK;
}

bool ics43434_overflowed(ics43434_handle_t mic)
{
    return mic->overflow;
}
