# ESP32S3_Luca_BSP

ESP32-S3 可复用 BSP 仓库，附带 ESP-IDF v5.5.6 初始化工程。仓库根目录的 `managed_components/` 保存 BSP 源码，每个子目录都是可以单独引用的 IDF 组件。

## 编译与烧录

在已激活的 ESP-IDF v5.5.6 终端中执行以下命令。首次编译会自动选择 ESP32-S3，并编译仓库中的全部 BSP。

```sh
git clone https://github.com/miemiess/ESP32S3_Luca_BSP.git
cd ESP32S3_Luca_BSP
idf.py -C workspace build
```

连接开发板后，将 `COM7` 换为实际串口，运行 `idf.py -C workspace -p COM7 flash monitor`。示例调用 `bsp_common` 计算 CRC32，预期串口输出包含 `BSP ready, CRC32 = CBF43926`。其他外设由应用按板卡接线自行初始化。

使用 VS Code 时，打开 `workspace/` 并选择 ESP-IDF v5.5.6 环境。应用入口在 [main.c](workspace/main/main.c)。

## BSP 目录

| 组件 | 用途 |
| --- | --- |
| [bsp_common](managed_components/bsp_common/) | 时间、CRC32、颜色及 PCM 工具 |
| [esp32s3_adc_battery](managed_components/esp32s3_adc_battery/) | ADC 电池电压采样 |
| [esp32s3_console](managed_components/esp32s3_console/) | USB Serial/JTAG 命令行 |
| [esp32s3_key](managed_components/esp32s3_key/) | GPIO 按键与去抖 |
| [esp32s3_led](managed_components/esp32s3_led/) | GPIO 单色指示灯 |
| [esp32s3_power](managed_components/esp32s3_power/) | 睡眠、唤醒及电源管理 |
| [esp32s3_storage](managed_components/esp32s3_storage/) | NVS 和数据分区读写 |
| [ics43434](managed_components/ics43434/) | ICS-43434 I2S 麦克风 |
| [max98357a](managed_components/max98357a/) | MAX98357A I2S 功放 |
| [ws2812](managed_components/ws2812/) | WS2812 / WS2812B RGB 灯 |

组件与 `miemiess/esp32s3-bsp` v0.2.0 同步（2026-12-02，新增浅睡低功耗，见 esp32s3_power 和 esp32s3_key 的 README）。各组件目录内的 README 提供接口与接线示例。

## 在其他工程中复用

例如，在另一个工程的 `main/idf_component.yml` 中声明以下依赖，即可使用 `#include "ws2812.h"`。首次构建需要本机 Git 有权读取此私有仓库。需要固定版本时，可将 `main` 换为已验证的提交 SHA。

```yaml
dependencies:
  ws2812:
    git: https://github.com/miemiess/ESP32S3_Luca_BSP.git
    path: managed_components/ws2812
    version: main
```

离线复用时，也可以把需要的组件目录复制到目标工程的 `components/`，然后在调用它的组件中声明 `PRIV_REQUIRES ws2812`。

## 新增 BSP

在仓库根目录新建 `managed_components/<组件名>/`，放入组件的 `CMakeLists.txt`、源码、公开头文件、`idf_component.yml` 和 README。工程会从各子目录的 `CMakeLists.txt` 自动发现组件。运行 `idf.py -C workspace build` 验证后，将该组件随 Git 提交。

`workspace/managed_components/` 是示例工程下载第三方依赖的缓存。维护自己的 BSP 时，请编辑仓库根目录的 `managed_components/`。
