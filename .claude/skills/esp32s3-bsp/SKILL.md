---
name: esp32s3-bsp
description: Use when adding, changing or reviewing a component in the ESP32S3_Luca_BSP driver library (github.com/miemiess/ESP32S3_Luca_BSP) (ESP32-S3, ESP-IDF), or when a project wires these components into its own bsp_board. Covers naming by hardware model, the handle-based API, what may and may not live in a driver, ISR and FreeRTOS rules, the files every component must ship, and how to verify and release.
---

# ESP32S3_Luca_BSP 组件开发规范

本库是 ESP32-S3 的 ESP-IDF 组件集合：每个外部芯片、每类片上外设一个组件，供多个工程复用。
新增或修改组件时逐条遵守；评审时用文末清单逐项检查。

## 1. 放什么、不放什么

放进本库：
- 外部芯片驱动（传感器、音频芯片、存储、显示、电源管理 IC……）
- ESP32-S3 片上外设的薄封装（在 ESP-IDF 驱动之上补齐常用默认值和常用操作）
- 与硬件无关、多个工程都会用到的函数（放 `bsp_common`）

不放进本库：
- 某块电路板的引脚表和装配代码 → 放在使用它的工程里（`components/bsp_board`，模板见 `templates/board`）
- 业务逻辑：状态机、协议、按键手势含义、灯效含义、控制算法（PID、滤波、姿态解算）
- 乐鑫官方组件已经做好的东西（`espressif/led_strip`、`espressif/button`、`espressif/esp_codec_dev` 等）：
  需要时在工程里直接引用官方组件；只有官方没有，或官方组件明显不适合时才自己写

## 2. 命名

| 类别 | 组件名 | 例子 |
|---|---|---|
| 外部芯片 | 芯片型号，全小写，去掉连字符 | `ics43434`、`max98357a`、`sht3x`、`w25qxx`、`es8311` |
| 片上外设 | `esp32s3_` + 功能 | `esp32s3_key`、`esp32s3_adc_battery`、`esp32s3_power` |
| 通用函数 | `bsp_common` | — |

- 公开的函数、类型、宏一律以组件名为前缀：`ics43434_new()`、`ics43434_config_t`、`ICS43434_CHANNEL_LEFT`
- 一个型号家族共用驱动时用家族名（`w25qxx`、`sht3x`），在 README 写明支持的具体型号

## 3. 接口风格（与 ESP-IDF 官方驱动一致）

```c
typedef struct {
    int i2s_port;           /* 引脚、端口、总线、参数全部由调用者给，0 尽量表示“用默认值” */
    int sck_gpio;
    ...
} xxx_config_t;

typedef struct xxx *xxx_handle_t;   /* 不透明句柄，结构体定义只在 .c 里 */

esp_err_t xxx_new(const xxx_config_t *config, xxx_handle_t *out);
esp_err_t xxx_del(xxx_handle_t dev);
esp_err_t xxx_read(xxx_handle_t dev, ...);
```

- **状态全部在句柄里，不用全局变量**，这样同一个型号可以挂多颗。芯片级的单例功能（深度睡眠、NVS 初始化）例外
- 能失败的函数一律返回 `esp_err_t`，用 ESP-IDF 的错误码；`new` 失败时释放已申请的全部资源
- `del` 让硬件回到安全状态（灯熄灭、功放关断、时钟停止）
- 头文件加 `extern "C"`，只 include 调用者真正需要的头；ESP-IDF 驱动类型尽量不出现在公开头文件里
- 单位写进名字或注释：`_ms`、`_us`、`_mv`、`_hz`、`_gpio`

## 4. 总线和寄存器（I2C / SPI 芯片）

- 驱动直接使用 ESP-IDF 的设备句柄：I2C 用 `i2c_master_bus_handle_t`（新驱动 `driver/i2c_master.h`），
  在 `xxx_new` 里 `i2c_master_bus_add_device()`；SPI 用 `spi_device_handle_t`。
  总线由调用者创建并传入，多个芯片共用一条总线
- 不再自造一层“总线接口”函数指针：本库只针对 ESP32-S3，ESP-IDF 的设备句柄已是线程安全的抽象
- 寄存器地址、位定义、命令字集中在 `xxx_reg.h`（不对外 include），.c 里不出现裸的 `0x1A`
- 上电时序、复位、芯片 ID 校验放在 `xxx_new` 里，ID 不对返回 `ESP_ERR_NOT_FOUND`

## 5. 中断与回调

- ISR / 驱动回调（如 I2S `on_recv_q_ovf`、GPIO 中断）只做：置标志、`xQueueSendFromISR`、
  `xTaskNotifyFromISR`；不打印日志、不做 Flash 操作、不调用会阻塞的函数
- 放进 ISR 的函数加 `IRAM_ATTR`（需 `#include "esp_attr.h"`），ISR 与任务共享的变量加 `volatile`
- 回调通过 `user_ctx` 拿到句柄，不依赖全局变量

## 6. FreeRTOS

- 驱动默认**不创建任务**：提供阻塞的读写函数，由调用者的任务驱动
- 组件确实需要后台任务时（如命令行），任务栈和优先级放在配置结构体里，由调用者决定，给出合理默认值
- 阻塞函数都带 `timeout_ms` 参数；不在驱动里无限等待
- 在头文件注释里写清线程安全性：“可在任意任务调用” / “同一个句柄只应由一个任务使用”

## 7. 每个组件必须带的文件

```text
managed_components/<name>/
├── CMakeLists.txt          idf_component_register；公开头文件需要的依赖用 REQUIRES，其余用 PRIV_REQUIRES
├── idf_component.yml       version（与仓库版本一致）、description、targets: [esp32s3]、dependencies: idf ">=5.4"
├── include/<name>.h        公开接口，文件头注释写：芯片要点、用法、线程安全性
├── <name>.c
├── <name>_reg.h            （有寄存器的芯片）
└── README.md               接线、配置项、最小代码、占用资源（外设 / 任务 / RAM）、数据手册链接、已实测的板子
examples/<name>/            最小可运行例程，引脚用 #define 写在文件顶部并注明“改成你的接线”
```

新组件还要：在根 README 的组件表加一行（“实测”先写“仅编译”）、在 CHANGELOG 记一条。`workspace/` 会自动包含 `managed_components/` 下的全部组件，`idf.py -C workspace build` 要能编过。

## 8. 验证与发布

1. 例程编译：`cd examples/<name> && idf.py build`，再整体编译 `idf.py -C workspace build`，要求**零警告**（ESP-IDF 默认 `-Werror=all`）
2. 上板：跑例程，确认功能；把板名和日期写进组件 README 的“已实测”和根 README 的“实测”列
3. 发布：更新 CHANGELOG，所有 `idf_component.yml` 的 version 改成新版本号，提交后打标签 `vX.Y.Z` 并推送标签
4. 接口不兼容的改动：1.0 之前升次版本号，之后升主版本号，并在 CHANGELOG 写迁移方法

## 评审清单

- [ ] 组件名 / 前缀符合第 2 节；组件里没有任何板级引脚常量
- [ ] 句柄式接口，无全局可变状态（芯片级单例除外），`new` 失败不泄漏资源
- [ ] `del` 让硬件回到安全状态
- [ ] 寄存器常量都在 `_reg.h`，没有魔数
- [ ] ISR / 回调里没有日志、阻塞调用、Flash 操作；共享变量 `volatile`
- [ ] 驱动内部没有私自创建任务；阻塞函数有超时
- [ ] 头文件写明线程安全性和单位
- [ ] README、例程、CHANGELOG 已更新；例程和 workspace 零警告编译
