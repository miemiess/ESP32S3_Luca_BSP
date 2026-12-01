# esp32s3_adc_battery

电池电压采样。

## 接线

电池 → 电阻分压（如 100k/100k）→ ADC1 引脚（GPIO1..10），分压点对地并 100 nF

## 占用资源

ADC1 的一个通道；每次读数约 32 ms（16 个样本 × 2 ms）

## 要点

- 必须有 eFuse 校准数据（曲线拟合方案），没有时 `new` 失败，不按理想值换算
- 截尾平均：排序后两端各丢 1/4
- ADC1 单元只能创建一次：与其他 ADC1 通道共用时把已有句柄填进 `shared_unit`
- 只给电压；电量百分比、低电量分级、回差属于业务

## 用法

最小代码见 [examples/esp32s3_adc_battery](../../examples/esp32s3_adc_battery/main/main.c)，接口说明见 [include/](include/)。

## 资料

ESP32-S3 Technical Reference Manual：ADC 章节

## 已实测

| 板子 | 日期 | 结果 |
|---|---|---|
| — | — | v0.1.0 仅编译验证 |
