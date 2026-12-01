/*
 * bsp_common：与硬件无关的常用功能函数（时间、CRC32、颜色、PCM、常用宏）。
 * 只依赖 ESP-IDF 的 esp_timer 和 FreeRTOS，可单独用于任何 ESP32-S3 工程。
 */
#pragma once

#include "bsp_color.h"
#include "bsp_crc32.h"
#include "bsp_pcm.h"
#include "bsp_time.h"
#include "bsp_util.h"
