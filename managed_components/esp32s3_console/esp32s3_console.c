#include "esp32s3_console.h"

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "driver/usb_serial_jtag.h"
#include "driver/usb_serial_jtag_vfs.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define DEFAULT_STACK       3072
#define DEFAULT_PRIORITY    2
#define DEFAULT_LINE_MAX    64

static const char *TAG = "console";

static bool s_installed;
static esp32s3_console_config_t s_config;

esp_err_t esp32s3_console_init(void)
{
    if (s_installed) return ESP_OK;
    usb_serial_jtag_driver_config_t config = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
    esp_err_t ret = usb_serial_jtag_driver_install(&config);
    if (ret != ESP_OK) return ret;
    usb_serial_jtag_vfs_use_driver();
    s_installed = true;
    return ESP_OK;
}

size_t esp32s3_console_read_line(char *line, size_t max)
{
    size_t len = 0;
    for (;;) {
        uint8_t ch;
        if (usb_serial_jtag_read_bytes(&ch, 1, portMAX_DELAY) != 1) continue;
        if (ch == '\r' || ch == '\n') {
            line[len] = '\0';
            return len;
        }
        if (len + 1 < max) line[len++] = (char)ch;
    }
}

/* 按空格 / Tab 原地拆分，返回参数个数 */
static int split(char *line, char **argv)
{
    int argc = 0;
    for (char *p = line; *p && argc < ESP32S3_CONSOLE_MAX_ARGS;) {
        while (*p == ' ' || *p == '\t') *p++ = '\0';
        if (!*p) break;
        argv[argc++] = p;
        while (*p && *p != ' ' && *p != '\t') ++p;
    }
    return argc;
}

static void print_help(void)
{
    ESP_LOGI(TAG, "commands:");
    ESP_LOGI(TAG, "  %-12s %s", "help", "list commands");
    for (size_t i = 0; i < s_config.command_count; ++i) {
        const esp32s3_console_cmd_t *cmd = &s_config.commands[i];
        ESP_LOGI(TAG, "  %-12s %s", cmd->name, cmd->help ? cmd->help : "");
    }
}

static void run(char *line)
{
    char *argv[ESP32S3_CONSOLE_MAX_ARGS];
    const int argc = split(line, argv);
    if (argc == 0) return;
    if (strcmp(argv[0], "help") == 0) {
        print_help();
        return;
    }
    for (size_t i = 0; i < s_config.command_count; ++i) {
        const esp32s3_console_cmd_t *cmd = &s_config.commands[i];
        if (strcmp(argv[0], cmd->name) != 0) continue;
        const int ret = cmd->fn(argc, argv);
        if (ret != 0) ESP_LOGW(TAG, "'%s' returned %d", cmd->name, ret);
        return;
    }
    ESP_LOGW(TAG, "unknown command '%s', type 'help'", argv[0]);
}

static void console_task(void *arg)
{
    char *line = malloc(s_config.line_max);
    if (!line) {
        ESP_LOGE(TAG, "no memory for line buffer");
        vTaskDelete(NULL);
        return;
    }
    for (;;) {
        esp32s3_console_read_line(line, s_config.line_max);
        run(line);
    }
}

esp_err_t esp32s3_console_start(const esp32s3_console_config_t *config)
{
    if (!config || (config->command_count && !config->commands)) return ESP_ERR_INVALID_ARG;
    s_config = *config;
    if (!s_config.task_stack) s_config.task_stack = DEFAULT_STACK;
    if (!s_config.task_priority) s_config.task_priority = DEFAULT_PRIORITY;
    if (!s_config.line_max) s_config.line_max = DEFAULT_LINE_MAX;

    esp_err_t ret = esp32s3_console_init();
    if (ret != ESP_OK) return ret;
    if (xTaskCreate(console_task, "console", s_config.task_stack, NULL, s_config.task_priority,
                    NULL) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    ESP_LOGI(TAG, "console on USB Serial/JTAG, type 'help'");
    return ESP_OK;
}
