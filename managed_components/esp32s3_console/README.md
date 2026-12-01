# esp32s3_console

USB Serial/JTAG 命令行。

## 接线

Type-C 直连 GPIO19/20（ESP32-S3 原生 USB），不需要 USB 转串口芯片

## 占用资源

USB Serial/JTAG 外设；1 个任务（栈 3 KB，优先级 2，可配置）

## 要点

- 安装驱动后日志也改走驱动；电脑没在读时日志最多等 50 ms 就丢弃，不会卡住业务
- 命令表 `{name, help, fn(argc, argv)}`，按空格拆参数（最多 8 个），内置 `help`
- 命令函数运行在控制台任务里，耗时操作应投递给业务任务
- 例程的 sdkconfig 把主控制台设为 USB Serial/JTAG（`CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=y`）

## 用法

最小代码见 [examples/esp32s3_console](../../examples/esp32s3_console/main/main.c)，接口说明见 [include/](include/)。

## 资料

—

## 已实测

| 板子 | 日期 | 结果 |
|---|---|---|
| — | — | v0.1.0 仅编译验证 |
