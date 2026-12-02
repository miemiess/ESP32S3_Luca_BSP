#include "bsp_board.h"

#include "esp_log.h"

static const char *TAG = "bsp_board";

static bsp_board_t s_board;

esp_err_t bsp_board_init(void)
{
    /* 先初始化指示灯，让它尽早处于熄灭状态 */
    const esp32s3_led_config_t led = {
        .gpio = BOARD_STATUS_LED_GPIO,
        .on_level = BOARD_STATUS_LED_ON_LEVEL,
    };
    esp_err_t ret = esp32s3_led_new(&led, &s_board.status_led);
    if (ret != ESP_OK) return ret;

    static const esp32s3_key_pin_t keys[BOARD_KEY_COUNT] = {
        [BOARD_KEY1] = {.gpio = BOARD_KEY1_GPIO, .active_level = BOARD_KEY_ACTIVE_LEVEL,
                        .internal_pull = true},
    };
    const esp32s3_key_config_t key_config = {.keys = keys, .count = BOARD_KEY_COUNT};
    ret = esp32s3_key_new(&key_config, &s_board.keys);
    if (ret != ESP_OK) return ret;

    const ws2812_config_t rgb = {
        .gpio = BOARD_RGB_GPIO,
        .led_count = BOARD_RGB_COUNT,
        .order = WS2812_ORDER_GRB,
        .max_brightness = BOARD_RGB_MAX_BRIGHTNESS,
    };
    if (ws2812_new(&rgb, &s_board.rgb) != ESP_OK) {
        ESP_LOGW(TAG, "RGB LED unavailable");      /* 非关键设备：告警后继续 */
        s_board.rgb = NULL;
    }
    ESP_LOGI(TAG, "%s ready", BOARD_NAME);
    return ESP_OK;
}

const bsp_board_t *bsp_board(void)
{
    return &s_board;
}
