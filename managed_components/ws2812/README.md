# ws2812

WS2812 / WS2812B 可寻址 RGB 灯。

## 接线

DIN 接 GPIO（灯带首颗）；5 V 供电时数据高电平阈值约 3.5 V，3.3 V 直连在临界上，长灯带建议加电平转换

## 占用资源

1 个 RMT TX 通道；每颗灯 3 字节 RAM；发送时阻塞约 30 µs/颗

## 要点

- 颜色用 0..255 逻辑亮度，驱动按 `max_brightness` 缩放（也用于限制电流）
- `set_pixel` / `fill` 只改缓冲，`refresh` 才发送；`ws2812_show()` 是单色便捷函数，颜色不变时不重发
- 支持 GRB（WS2812 常见）和 RGB 顺序
- 同一个句柄只应由一个任务操作

## 用法

最小代码见 [examples/ws2812](../../examples/ws2812/main/main.c)，接口说明见 [include/](include/)。

## 资料

Worldsemi WS2812B Datasheet

## 已实测

| 板子 | 日期 | 结果 |
|---|---|---|
| — | — | v0.1.0 仅编译验证 |
