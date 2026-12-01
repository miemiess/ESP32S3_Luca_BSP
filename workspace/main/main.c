#include <inttypes.h>
#include "bsp_crc32.h"
#include "esp_log.h"

void app_main(void)
{
    static const char sample[] = "123456789";
    uint32_t crc = bsp_crc32(0, sample, sizeof(sample) - 1);
    ESP_LOGI("luca_bsp", "BSP ready, CRC32 = %08" PRIX32, crc);
}
