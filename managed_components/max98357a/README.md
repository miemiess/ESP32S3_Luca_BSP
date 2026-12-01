# max98357a

Maxim MAX98357A I2S D 类功放。

## 接线

BCLK、LRCLK、DIN 接 GPIO；SD_MODE 接 GPIO（可关断）或直连 VDD（只能停时钟静音）；GAIN_SLOT 选固定增益

## 占用资源

1 个 I2S 端口（TX）；可选 1 个 GPIO（SD_MODE）；RAM ≈ frames_per_write × 4 字节

## 要点

- 单声道 PCM16 复制到左右声道，SD_MODE 选哪个声道都能出声
- `start` 可带第一段数据：先预装进 DMA 再启动时钟，开头没有静音空隙
- `stop` 停止时钟；有 SD_MODE GPIO 时同时关断功放（省电、无底噪）
- 软件音量 0..100%，可运行中修改

## 用法

最小代码见 [examples/max98357a](../../examples/max98357a/main/main.c)，接口说明见 [include/](include/)。

## 资料

Maxim (Analog Devices) MAX98357A/B Datasheet

## 已实测

| 板子 | 日期 | 结果 |
|---|---|---|
| — | — | v0.1.0 仅编译验证 |
