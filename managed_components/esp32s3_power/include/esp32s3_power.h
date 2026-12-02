/*
 * ESP32-S3 电源管理（芯片级功能，除唤醒锁外没有句柄）：
 *   深度睡眠与唤醒原因、浅睡（自动 / 手动）、唤醒锁、重启、Flash 容量查询。
 *
 * 深度睡眠：除 RTC 外全部断电，唤醒后芯片重新启动（从 app_main 开始），BLE 连接断开。
 * 浅睡（light sleep）：CPU 暂停，RAM 和外设寄存器保持，醒来从原处继续执行；
 *   配合 BLE modem sleep 时 BLE 广播和连接可以保持。
 *
 * 自动浅睡要求的 sdkconfig：
 *   CONFIG_PM_ENABLE=y
 *   CONFIG_FREERTOS_USE_TICKLESS_IDLE=y
 *   同时用 BLE 时：CONFIG_BT_CTRL_MODEM_SLEEP=y，低功耗时钟选能在浅睡下工作的：
 *     有 32.768 kHz 晶振 → CONFIG_BT_CTRL_LPCLK_SEL_EXT_32K_XTAL；
 *     没有 → CONFIG_BT_CTRL_LPCLK_SEL_MAIN_XTAL + CONFIG_BT_CTRL_MAIN_XTAL_PU_DURING_LIGHT_SLEEP
 *     （主晶振浅睡时不断电，电流比 32 kHz 方案高）。
 *   控制台走 USB Serial/JTAG 时建议 CONFIG_USJ_NO_AUTO_LS_ON_CONNECTION=y：插着 USB 不浅睡，日志不断。
 *
 * 只有当所有任务都阻塞超过 CONFIG_FREERTOS_IDLE_TIME_BEFORE_SLEEP 个节拍时系统才会浅睡。
 * 周期很短的轮询任务（比如每 10 ms 扫一次按键）会让芯片一直醒着：空闲时应改为阻塞等待事件，
 * 按键可用 esp32s3_key_wait_press()。
 *
 * 浅睡期间的 GPIO：ESP-IDF 默认（CONFIG_ESP_SLEEP_GPIO_RESET_WORKAROUND）把所有引脚隔离
 * （不输出、无上下拉、悬空）。要保持输出电平的引脚（指示灯、WS2812 数据线、I2S 时钟线）
 * 用 esp32s3_power_light_sleep_keep_pins() 排除；唤醒引脚由 esp32s3_power_light_sleep_wake_pins() 自动排除。
 *
 * 线程安全：配置类函数（pm_configure、wake_pins、keep_pins）在启动时由一个任务调用；
 * 唤醒锁的 acquire / release 可在任意任务调用。
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ESP32S3_WAKE_POWER_ON = 0,  /* 上电、复位、烧录后：不是从睡眠唤醒 */
    ESP32S3_WAKE_PIN,           /* EXT0 / EXT1 / GPIO 引脚 */
    ESP32S3_WAKE_TIMER,
    ESP32S3_WAKE_OTHER,         /* 触摸、ULP、UART 等 */
} esp32s3_wake_cause_t;

/* ---------------- 本次启动的原因 ----------------
 * 结果在第一次调用（或第一次经本组件浅睡之前）记下，之后的浅睡不会改变它。 */

esp32s3_wake_cause_t esp32s3_power_wake_cause(void);

/* 本次启动由 EXT1 唤醒时，触发唤醒的引脚位图（1ULL << gpio），其他情况为 0 */
uint64_t esp32s3_power_wake_pins(void);

/* ---------------- 深度睡眠 ---------------- */

/* 进入深度睡眠（唤醒后芯片重新启动）。不返回。
 *  pin_mask  任一引脚到达唤醒电平即唤醒，须为 RTC GPIO（GPIO0..21）；0 表示不用引脚唤醒
 *  wake_low  true：低电平唤醒，睡眠期间用 RTC 上拉保持高电平；false：相反
 *  timer_us  定时唤醒，0 表示不用
 * 调用前应先关灯、停外设，并等唤醒键松开，否则会立刻被唤醒。 */
void esp32s3_power_deep_sleep(uint64_t pin_mask, bool wake_low, uint64_t timer_us,
                              const char *reason) __attribute__((noreturn));

/* ---------------- 浅睡 ---------------- */

typedef struct {
    int max_freq_mhz;       /* 有任务运行时的 CPU 频率（80 / 160 / 240）；0 = CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ */
    int min_freq_mhz;       /* 空闲时的 CPU 频率；0 = 主晶振频率（40）。用 BLE 时不能低于主晶振频率 */
    bool light_sleep;       /* true：空闲时自动浅睡；false：只做动态调频 */
} esp32s3_power_pm_config_t;

/* 打开动态调频和（可选的）自动浅睡，可多次调用以切换。
 * sdkconfig 未开 CONFIG_PM_ENABLE，或要求浅睡却没开 CONFIG_FREERTOS_USE_TICKLESS_IDLE 时
 * 返回 ESP_ERR_NOT_SUPPORTED。 */
esp_err_t esp32s3_power_pm_configure(const esp32s3_power_pm_config_t *config);

/* 浅睡期间引脚到达电平即唤醒（自动和手动浅睡都有效），用于按键：按下立即醒来。
 * 引脚须已配置为数字输入（如 esp32s3_key_new 之后）；它们的中断类型会被设成同一电平触发，
 * 但不打开 CPU 中断。唤醒电平保持期间（键按住）芯片不会进入浅睡。
 *  wake_low  true：低电平唤醒；false：高电平唤醒 */
esp_err_t esp32s3_power_light_sleep_wake_pins(uint64_t pin_mask, bool wake_low);

/* 浅睡期间这些引脚保持正常配置（输出电平、上下拉不变），不被隔离 */
esp_err_t esp32s3_power_light_sleep_keep_pins(uint64_t pin_mask);

/* 立即浅睡，直到 wake_pins 设置的引脚、timer_us 到时（0 = 不用定时）或其他已开的唤醒源唤醒。
 * 返回唤醒原因。BLE 运行时须满足文件头的 sdkconfig 要求。 */
esp32s3_wake_cause_t esp32s3_power_light_sleep(uint64_t timer_us);

/* ---------------- 唤醒锁 ----------------
 * 持有期间系统不进入自动浅睡（CPU 频率不受影响）。I2S、RMT 等 ESP-IDF 驱动工作时自带锁，
 * 不用再加；业务需要“这段时间别睡”时（例如等外部芯片响应）用它。
 * 未开 CONFIG_PM_ENABLE 时也能创建，acquire / release 什么都不做，业务代码不用条件编译。
 * acquire / release 要成对调用，可嵌套。 */

typedef struct esp32s3_power_lock *esp32s3_power_lock_handle_t;

esp_err_t esp32s3_power_lock_new(const char *name, esp32s3_power_lock_handle_t *out);
esp_err_t esp32s3_power_lock_del(esp32s3_power_lock_handle_t lock);
esp_err_t esp32s3_power_lock_acquire(esp32s3_power_lock_handle_t lock);
esp_err_t esp32s3_power_lock_release(esp32s3_power_lock_handle_t lock);

/* ---------------- 其他 ---------------- */

/* 软件重启（先等 50 ms 让日志输出完）。不返回 */
void esp32s3_power_restart(void) __attribute__((noreturn));

/* 芯片实际连接的 Flash 容量（字节），读取失败返回 0 */
uint32_t esp32s3_power_flash_size(void);

#ifdef __cplusplus
}
#endif
