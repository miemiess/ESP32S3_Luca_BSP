# ics43434

TDK InvenSense ICS-43434 I2S MEMS 麦克风。

## 接线

SCK→`sck_gpio`，WS→`ws_gpio`，SD→`sd_gpio`（建议 100k 下拉）；L/R 接 GND 为左声道、接 VDD 为右声道

## 占用资源

1 个 I2S 端口（RX）；RAM ≈ frames_per_read × decimation × 4 字节

## 要点

- 24 位数据占 32 位时隙，驱动只取高 16 位，输出单声道 PCM16
- SCK 下限约 1 MHz：16 kHz 采样（SCK 1.024 MHz）在下限附近，不出数据或底噪大时设 `decimation = 2/3`
- 启动后约 100 ms 数据不稳定，建议丢弃
- `ics43434_overflowed()`：读取不及时导致 DMA 丢样时为 true，`start` 时清零
- 正常说话音量偏小，`gain` 通常取 2～8，过大会削顶（已做饱和）

## 用法

最小代码见 [examples/ics43434](../../examples/ics43434/main/main.c)，接口说明见 [include/](include/)。

## 资料

TDK InvenSense ICS-43434 Datasheet

## 已实测

| 板子 | 日期 | 结果 |
|---|---|---|
| — | — | v0.1.0 仅编译验证 |
