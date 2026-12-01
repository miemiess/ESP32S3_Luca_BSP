#include "max98357a.h"

#include <stdbool.h>
#include <stdlib.h>
#include "driver/gpio.h"
#include "driver/i2s_std.h"

#define DEFAULT_DMA_DESC        8
#define START_WRITE_TIMEOUT_MS  500

struct max98357a {
    i2s_chan_handle_t tx;
    int sd_mode_gpio;
    bool enabled;
    volatile uint8_t volume;
    uint32_t frames;
    int16_t stereo[];           /* frames 个立体声帧 */
};

static void set_shutdown(struct max98357a *amp, bool shutdown)
{
    if (amp->sd_mode_gpio >= 0) gpio_set_level(amp->sd_mode_gpio, shutdown ? 0 : 1);
}

static void release(struct max98357a *amp)
{
    if (amp->enabled) i2s_channel_disable(amp->tx);
    if (amp->tx) i2s_del_channel(amp->tx);
    set_shutdown(amp, true);
    free(amp);
}

/* 单声道 → 立体声并乘音量，返回字节数 */
static size_t convert(struct max98357a *amp, const int16_t *pcm, size_t samples)
{
    const int32_t volume = amp->volume;
    for (size_t i = 0; i < samples; ++i) {
        const int16_t value = (int16_t)((int32_t)pcm[i] * volume / 100);
        amp->stereo[i * 2] = value;
        amp->stereo[i * 2 + 1] = value;
    }
    return samples * 2 * sizeof(int16_t);
}

esp_err_t max98357a_new(const max98357a_config_t *config, max98357a_handle_t *out)
{
    if (!config || !out || config->sample_rate == 0) return ESP_ERR_INVALID_ARG;
    const uint32_t frames =
        config->frames_per_write ? config->frames_per_write : config->sample_rate / 50;
    struct max98357a *amp = calloc(1, sizeof(*amp) + (size_t)frames * 2 * sizeof(int16_t));
    if (!amp) return ESP_ERR_NO_MEM;
    amp->sd_mode_gpio = config->sd_mode_gpio;
    amp->volume = config->volume > 100 ? 100 : config->volume;
    amp->frames = frames;

    esp_err_t ret = ESP_OK;
    if (amp->sd_mode_gpio >= 0) {
        gpio_set_level(amp->sd_mode_gpio, 0);       /* 先关断，避免上电爆音 */
        const gpio_config_t io = {
            .pin_bit_mask = 1ULL << amp->sd_mode_gpio,
            .mode = GPIO_MODE_OUTPUT,
        };
        ret = gpio_config(&io);
    }

    i2s_chan_config_t chan = I2S_CHANNEL_DEFAULT_CONFIG(config->i2s_port, I2S_ROLE_MASTER);
    chan.dma_desc_num = config->dma_desc_num ? config->dma_desc_num : DEFAULT_DMA_DESC;
    chan.dma_frame_num = frames;
    chan.auto_clear = true;         /* 没有新数据时输出静音 */
    if (ret == ESP_OK) ret = i2s_new_channel(&chan, &amp->tx, NULL);

    const i2s_std_config_t std = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(config->sample_rate),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,
                                                        I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = config->bclk_gpio,
            .ws = config->lrclk_gpio,
            .dout = config->din_gpio,
            .din = I2S_GPIO_UNUSED,
        },
    };
    if (ret == ESP_OK) ret = i2s_channel_init_std_mode(amp->tx, &std);
    if (ret != ESP_OK) {
        release(amp);
        return ret;
    }
    *out = amp;
    return ESP_OK;
}

esp_err_t max98357a_del(max98357a_handle_t amp)
{
    if (!amp) return ESP_ERR_INVALID_ARG;
    release(amp);
    return ESP_OK;
}

esp_err_t max98357a_start(max98357a_handle_t amp, const int16_t *first, size_t samples)
{
    if (amp->enabled) return ESP_ERR_INVALID_STATE;
    size_t head = 0;
    esp_err_t ret = ESP_OK;
    if (first && samples > 0) {
        /* 第一块先预装进 DMA，没装下的部分启动后再写 */
        const size_t chunk = samples < amp->frames ? samples : amp->frames;
        const size_t bytes = convert(amp, first, chunk);
        size_t loaded = 0;
        ret = i2s_channel_preload_data(amp->tx, amp->stereo, bytes, &loaded);
        head = loaded / (2 * sizeof(int16_t));
    }
    if (ret == ESP_OK) {
        set_shutdown(amp, false);
        ret = i2s_channel_enable(amp->tx);
    }
    amp->enabled = (ret == ESP_OK);
    if (ret != ESP_OK) {
        set_shutdown(amp, true);
        return ret;
    }
    if (head >= samples) return ESP_OK;
    return max98357a_write(amp, first + head, samples - head, START_WRITE_TIMEOUT_MS);
}

esp_err_t max98357a_write(max98357a_handle_t amp, const int16_t *pcm, size_t samples,
                          uint32_t timeout_ms)
{
    if (!amp->enabled) return ESP_ERR_INVALID_STATE;
    while (samples > 0) {
        const size_t chunk = samples < amp->frames ? samples : amp->frames;
        const size_t bytes = convert(amp, pcm, chunk);
        size_t written = 0;
        esp_err_t ret = i2s_channel_write(amp->tx, amp->stereo, bytes, &written, timeout_ms);
        if (ret != ESP_OK) return ret;
        pcm += chunk;
        samples -= chunk;
    }
    return ESP_OK;
}

esp_err_t max98357a_stop(max98357a_handle_t amp)
{
    set_shutdown(amp, true);
    if (!amp->enabled) return ESP_OK;
    amp->enabled = false;
    return i2s_channel_disable(amp->tx);
}

void max98357a_set_volume(max98357a_handle_t amp, uint8_t volume)
{
    amp->volume = volume > 100 ? 100 : volume;
}
