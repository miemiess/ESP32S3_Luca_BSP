# esp32s3_led

GPIO 单色指示灯。

## 接线

LED + 限流电阻接 GPIO；高有效（GPIO→LED→GND）或低有效（3.3 V→LED→GPIO）

## 占用资源

1 个 GPIO

## 要点

- 初始化时先写熄灭电平再切换为输出，上电不会闪一下
- `del` 只熄灭不复位引脚（复位会打开上拉，高有效的灯可能微亮）
- 需要调光时用 LEDC，后续版本再加

## 用法

最小代码见 [examples/esp32s3_led](../../examples/esp32s3_led/main/main.c)，接口说明见 [include/](include/)。

## 资料

—

## 已实测

| 板子 | 日期 | 结果 |
|---|---|---|
| — | — | v0.1.0 仅编译验证 |
