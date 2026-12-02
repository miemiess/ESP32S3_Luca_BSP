/* esp32s3_storage 例程：NVS 开机计数，每次复位加 1 */
#include "esp32s3_nvs.h"
#include "esp_log.h"

void app_main(void)
{
    ESP_ERROR_CHECK(esp32s3_nvs_init());
    nvs_handle_t nvs;
    ESP_ERROR_CHECK(esp32s3_nvs_open("example", &nvs));
    const uint32_t boots = esp32s3_nvs_get_u32(nvs, "boots", 0) + 1;
    ESP_ERROR_CHECK(esp32s3_nvs_set_u32(nvs, "boots", boots));
    ESP_LOGI("example", "boot count %lu (press RESET to increase)", (unsigned long)boots);
}
