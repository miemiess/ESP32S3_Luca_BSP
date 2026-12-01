# bsp_common

与硬件无关的常用函数。

## 接线

—

## 占用资源

无（纯函数；`bsp_time` 基于 esp_timer）

## 要点

`bsp_common.h` 汇总了下面全部头文件：

| 头文件 | 内容 |
|---|---|
| `bsp_time.h` | `bsp_time_us/ms/s()` 开机时长，`bsp_delay_ms()` |
| `bsp_crc32.h` | CRC32/ISO-HDLC（与 zlib、Python `binascii.crc32` 相同），可分段累加 |
| `bsp_color.h` | 色环、按时间循环的彩虹、三角波呼吸、方波闪烁 |
| `bsp_pcm.h` | 立体声取单声道 + 抽取 + 增益（饱和）、单声道转立体声、软件音量 |
| `bsp_util.h` | `BSP_ARRAY_SIZE`、`BSP_MIN/MAX/CLAMP`、`BSP_DIV_ROUND_UP`、`BSP_BIT`、`BSP_ARRAY_REMOVE` |

## 用法

最小代码见 [examples/bsp_common](../../examples/bsp_common/main/main.c)，接口说明见 [include/](include/)。

## 资料

—

## 已实测

| 板子 | 日期 | 结果 |
|---|---|---|
| — | — | v0.1.0 仅编译验证 |
