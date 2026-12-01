# esp32s3_power

电源管理（芯片级，无句柄）。

## 接线

唤醒键须接 RTC GPIO（GPIO0..21）

## 占用资源

—

## 要点

- `esp32s3_power_deep_sleep(pin_mask, wake_low, timer_us, reason)`：EXT1 任一引脚唤醒和/或定时唤醒，睡眠期间用 RTC 上下拉保持非唤醒电平
- 调用前要先关灯、停外设，并**等唤醒键松开**，否则会立刻被唤醒
- `esp32s3_power_wake_cause()` / `esp32s3_power_wake_pins()` 判断本次启动原因
- `esp32s3_power_flash_size()` 用于启动时核对实际 Flash 容量是否满足分区表

## 用法

最小代码见 [examples/esp32s3_power](../../examples/esp32s3_power/main/main.c)，接口说明见 [include/](include/)。

## 资料

ESP32-S3 Technical Reference Manual：Low-power Management 章节

## 已实测

| 板子 | 日期 | 结果 |
|---|---|---|
| — | — | v0.1.0 仅编译验证 |
