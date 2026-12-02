# 更新记录

2026-12-02 起本仓库（ESP32S3_Luca_BSP）是唯一的主仓库，组件目录为 `managed_components/`，
取代原来的 `miemiess/esp32s3-bsp`（组件在 `components/`）。下面的历史记录沿用原仓库。

## v0.2.0 — 2026-12-02

新增浅睡低功耗，接口只增不改，v0.1.0 的调用方无需修改。

- `esp32s3_power`：自动浅睡与动态调频 `esp32s3_power_pm_configure()`；浅睡按键唤醒 `esp32s3_power_light_sleep_wake_pins()`；
  浅睡时保持引脚电平 `esp32s3_power_light_sleep_keep_pins()`；手动浅睡 `esp32s3_power_light_sleep()`；
  唤醒锁 `esp32s3_power_lock_*()`（未开 `CONFIG_PM_ENABLE` 时为空操作）
- `esp32s3_power`：唤醒原因在第一次查询或第一次浅睡前记下，浅睡后再查仍是本次启动的原因；`ESP_SLEEP_WAKEUP_GPIO` 归为引脚唤醒
- `esp32s3_key`：`esp32s3_key_wait_press()` 用 GPIO 电平中断阻塞等待按下
- 例程：`esp32s3_power` 演示自动浅睡、手动浅睡、深度睡眠；`esp32s3_key` 空闲时改为中断等待
- 仍然只做了编译验证

## v0.1.0 — 2026-12-01

首个版本，驱动逻辑来自 LuckyLink 挂坠固件，库化时改为句柄式接口。

- `bsp_common`：时间、CRC32/ISO-HDLC、颜色（色环/彩虹/呼吸/闪烁）、PCM（取声道/抽取/增益/音量/单转立体声）、常用宏
- `esp32s3_key`：GPIO 按键组 + 去抖器；初始化时自动释放 RTC 引脚
- `esp32s3_led`：GPIO 指示灯
- `esp32s3_adc_battery`：ADC1 电池电压，曲线拟合校准、截尾平均、分压换算，可共用 ADC 单元
- `esp32s3_power`：深度睡眠（EXT1 引脚 / 定时唤醒）、唤醒原因与唤醒引脚、重启、Flash 容量
- `esp32s3_storage`：NVS 初始化与写入即提交封装、数据分区查找与按扇区擦除
- `esp32s3_console`：USB Serial/JTAG 按行读取、命令表 + 内置 help
- `ws2812`：RMT 驱动，多颗串联，亮度上限，GRB/RGB
- `ics43434`：I2S 麦克风 → 单声道 PCM16，声道选择、抽取、增益、溢出检测
- `max98357a`：I2S 功放 ← 单声道 PCM16，预装首块数据、软件音量、SD_MODE 关断
- 每个组件一个最小例程；CI 用 ESP-IDF v5.5 编译全部例程
- 全部组件只做了编译验证，尚未在实物上测试库版本
