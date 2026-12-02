/* esp32s3_console 例程：Type-C 原生 USB 上的命令行，输入 help 查看命令 */
#include <stdlib.h>
#include "esp32s3_console.h"
#include "esp32s3_power.h"
#include "esp_log.h"
#include "esp_timer.h"

static const char *TAG = "example";

static int cmd_echo(int argc, char **argv)
{
    for (int i = 1; i < argc; ++i) ESP_LOGI(TAG, "arg%d = '%s'", i, argv[i]);
    return 0;
}

static int cmd_uptime(int argc, char **argv)
{
    ESP_LOGI(TAG, "uptime %lld ms", (long long)(esp_timer_get_time() / 1000));
    return 0;
}

static int cmd_reboot(int argc, char **argv)
{
    esp32s3_power_restart();
}

void app_main(void)
{
    static const esp32s3_console_cmd_t commands[] = {
        {"echo", "echo <args...>  print arguments", cmd_echo},
        {"uptime", "milliseconds since boot", cmd_uptime},
        {"reboot", "software restart", cmd_reboot},
    };
    const esp32s3_console_config_t config = {
        .commands = commands,
        .command_count = sizeof(commands) / sizeof(commands[0]),
    };
    ESP_ERROR_CHECK(esp32s3_console_start(&config));
}
