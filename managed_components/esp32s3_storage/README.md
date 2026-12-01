# esp32s3_storage

NVS 与数据分区工具。

## 接线

—

## 占用资源

NVS 分区；自定义 data 分区

## 要点

- `esp32s3_nvs_init()`：版本不兼容或没有空页时整区擦除重建
- `esp32s3_nvs_save/set_u32/set_u8/erase()`：写入后立即 commit；`save` 长度为 0 等于删除；删除不存在的键视为成功
- `esp32s3_nvs_load_exact()`：长度不符视为失败，防止结构体改版后读到半截数据
- `esp32s3_partition_find()` / `esp32s3_partition_erase()`：按标签找 data 分区、按扇区对齐擦除

## 用法

最小代码见 [examples/esp32s3_storage](../../examples/esp32s3_storage/main/main.c)，接口说明见 [include/](include/)。

## 资料

—

## 已实测

| 板子 | 日期 | 结果 |
|---|---|---|
| — | — | v0.1.0 仅编译验证 |
