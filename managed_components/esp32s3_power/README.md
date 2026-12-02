# esp32s3_power

电源管理（芯片级；唤醒锁有句柄）：深度睡眠、浅睡（自动 / 手动）、唤醒锁、唤醒原因、重启、Flash 容量。

## 接线

深度睡眠的唤醒键须接 RTC GPIO（GPIO0..21）；浅睡唤醒任何 GPIO 都可以

## 占用资源

无任务、无中断；唤醒锁每个一次小块堆内存

## 要点

- `esp32s3_power_deep_sleep(pin_mask, wake_low, timer_us, reason)`：EXT1 任一引脚唤醒和/或定时唤醒，睡眠期间用 RTC 上下拉保持非唤醒电平
- 调用前要先关灯、停外设，并**等唤醒键松开**，否则会立刻被唤醒
- `esp32s3_power_wake_cause()` / `esp32s3_power_wake_pins()` 判断本次启动原因
- `esp32s3_power_flash_size()` 用于启动时核对实际 Flash 容量是否满足分区表
- 唤醒原因在第一次查询（或第一次浅睡）前记下，之后的浅睡不会改变它

### 浅睡

- `esp32s3_power_pm_configure()`：动态调频 + 空闲自动浅睡。需要 `CONFIG_PM_ENABLE`、`CONFIG_FREERTOS_USE_TICKLESS_IDLE`；
  同时用 BLE 还要 `CONFIG_BT_CTRL_MODEM_SLEEP`，没有 32.768 kHz 晶振时选 `CONFIG_BT_CTRL_LPCLK_SEL_MAIN_XTAL`
  + `CONFIG_BT_CTRL_MAIN_XTAL_PU_DURING_LIGHT_SLEEP`。控制台走 USB Serial/JTAG 时建议 `CONFIG_USJ_NO_AUTO_LS_ON_CONNECTION`
- `esp32s3_power_light_sleep_wake_pins()`：按键电平唤醒浅睡（任意 GPIO）
- `esp32s3_power_light_sleep_keep_pins()`：ESP-IDF 默认在浅睡时隔离所有 GPIO（悬空），指示灯、WS2812 数据线、I2S 时钟线要用它保持电平
- `esp32s3_power_light_sleep()`：手动浅睡，醒来从原处继续，返回唤醒原因
- `esp32s3_power_lock_*()`：唤醒锁，持有期间不自动浅睡；未开 `CONFIG_PM_ENABLE` 时是空操作。I2S、RMT 驱动工作时自带锁
- **只有所有任务都阻塞超过 `CONFIG_FREERTOS_IDLE_TIME_BEFORE_SLEEP` 个节拍才会浅睡**：周期 10 ms 的轮询会让芯片一直醒着，
  空闲时改成阻塞等待事件（按键用 `esp32s3_key_wait_press()`）

## 用法

最小代码见 [examples/esp32s3_power](../../examples/esp32s3_power/main/main.c)，接口说明见 [include/](include/)。

## 资料

ESP32-S3 Technical Reference Manual：Low-power Management 章节

## 已实测

| 板子 | 日期 | 结果 |
|---|---|---|
| — | — | v0.1.0 仅编译验证 |
