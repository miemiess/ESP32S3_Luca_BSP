# ESP32S3_Luca_BSP

ESP32-S3 的可复用驱动库（ESP-IDF 组件）。每个外部芯片、每类片上外设一个组件，新工程按需引用，不用拷代码。

- 目标芯片：ESP32-S3；ESP-IDF ≥ 5.4（在 v5.5.6 上编译验证）
- 组件源码在仓库根目录的 `managed_components/`，每个子目录都是可以单独引用的 IDF 组件
- 组件按**硬件型号**命名：外部芯片用型号（`ws2812`、`ics43434`），ESP32-S3 片上外设用 `esp32s3_` 前缀
- 组件互相独立，只依赖 ESP-IDF；引脚、端口全部由调用者在配置结构体里传入
- 每块具体电路板的引脚表和装配代码**不放在本库**，放在使用它的工程里（见 [templates/board](templates/board)）

本仓库 2026-12-02 起是唯一的主仓库，取代原来的 `miemiess/esp32s3-bsp`（已停用；版本号和标签沿用）。

## 组件

| 组件 | 硬件 | 功能 | 实测 |
|---|---|---|---|
| [bsp_common](managed_components/bsp_common) | — | 时间、CRC32、颜色（色环/呼吸/闪烁）、PCM 处理、常用宏 | 仅编译 |
| [esp32s3_key](managed_components/esp32s3_key) | GPIO | 多键读取（自动释放 RTC 引脚）、中断等待按下、去抖器 | 仅编译 |
| [esp32s3_led](managed_components/esp32s3_led) | GPIO | 单色指示灯 | 仅编译 |
| [esp32s3_adc_battery](managed_components/esp32s3_adc_battery) | ADC1 | 校准、截尾平均、分压换算的电池电压 | 仅编译 |
| [esp32s3_power](managed_components/esp32s3_power) | 系统 | 深度睡眠（EXT1 / 定时唤醒）、浅睡（自动 / 手动，按键唤醒）、唤醒锁、唤醒原因、重启、Flash 容量 | 仅编译 |
| [esp32s3_storage](managed_components/esp32s3_storage) | Flash | NVS 初始化与“写入即提交”封装、数据分区查找与擦除 | 仅编译 |
| [esp32s3_console](managed_components/esp32s3_console) | USB Serial/JTAG | 按行读取、命令表 + 内置 help | 仅编译 |
| [ws2812](managed_components/ws2812) | WS2812 / WS2812B | RMT 驱动，多颗串联，亮度上限 | 仅编译 |
| [ics43434](managed_components/ics43434) | TDK ICS-43434 | I2S 麦克风 → 单声道 PCM16，抽取、增益、溢出检测 | 仅编译 |
| [max98357a](managed_components/max98357a) | Maxim MAX98357A | I2S 功放 ← 单声道 PCM16，软件音量、SD_MODE 关断 | 仅编译 |

“实测”一栏只写在实物上跑通过的板子和日期。驱动逻辑来自 LuckyLink 固件，库化时改成了句柄式接口，
库版本本身还没上板，所以先全部标“仅编译”，跑通一项改一项。

## 在工程里使用

在工程的 `main/idf_component.yml`（或板级组件的 `idf_component.yml`）里按需列出组件，按标签锁定版本
（私有仓库需要本机 git 有访问权限）：

```yaml
dependencies:
  ws2812:
    git: https://github.com/miemiess/ESP32S3_Luca_BSP.git
    path: managed_components/ws2812
    version: v0.2.0         # 锁定标签，库升级不会影响旧工程
  esp32s3_power:
    git: https://github.com/miemiess/ESP32S3_Luca_BSP.git
    path: managed_components/esp32s3_power
    version: v0.2.0
```

`idf.py build` 时自动拉取到工程的 `managed_components/`。在调用它的组件的 `PRIV_REQUIRES` 里写上组件名即可 include。
升级标签后运行一次 `idf.py update-dependencies`，否则没改来源的依赖会继续锁在旧提交上。

本地同时改库代码时，把那一项的 `git` / `path` / `version` 换成
`override_path: "E:/workfloder/ESP32S3_Luca_BSP/managed_components/<组件>"`（同时写着 `git` 时 `override_path` 会被忽略），
改完发版后再换回来。离线时也可以把组件目录复制到目标工程的 `components/`。

## 编译验证

在已激活的 ESP-IDF v5.5.6 终端中：

```sh
idf.py -C workspace build                 # 一次编译 managed_components/ 下的全部组件
cd examples/esp32s3_power && idf.py build # 单个组件的最小例程（开着 MINIMAL_BUILD，能暴露漏写的依赖）
```

`workspace/` 的示例调用 `bsp_common` 计算 CRC32，烧录后串口输出 `BSP ready, CRC32 = CBF43926`。
`workspace/managed_components/` 是示例工程下载第三方依赖的缓存，维护 BSP 时编辑仓库根目录的 `managed_components/`。

## 推荐的工程分层

```text
你的工程/
├── components/bsp_board/     本板引脚表 bsp_board_config.h + 装配（从 templates/board 复制）
└── main/                     业务层：只 include bsp_board.h，不直接碰 ESP-IDF 外设驱动
         ↓ 依赖
ESP32S3_Luca_BSP/managed_components/   本库：与板子、业务都无关的驱动和通用函数
```

## 统一的接口风格

```c
xxx_config_t cfg = { .gpio = ..., ... };        // 引脚、端口、参数全部由调用者给
xxx_handle_t dev;
ESP_ERROR_CHECK(xxx_new(&cfg, &dev));           // 创建（可同时挂多颗同型号芯片）
xxx_do_something(dev, ...);                     // 返回 esp_err_t
xxx_del(dev);                                   // 释放资源，硬件回到安全状态
```

- 状态全部在句柄里，没有全局变量；芯片级的功能（睡眠、NVS 初始化）例外，用普通函数
- 驱动内部**不创建任务**；确实需要后台任务的（如 `esp32s3_console`），栈和优先级由调用者传入
- 中断回调只置标志或入队；线程安全性在头文件注释里写明
- 芯片寄存器地址、位定义集中放在 `xxx_reg.h`（I2C/SPI 芯片）

完整规范见 [.claude/skills/esp32s3-bsp/SKILL.md](.claude/skills/esp32s3-bsp/SKILL.md)，新增组件请照它来。

## 目录

```text
managed_components/<组件>/   CMakeLists.txt、idf_component.yml、include/、源文件、README.md
examples/<组件>/             每个组件一个最小例程，可直接 idf.py build flash monitor
workspace/                  编译全部组件的工程
templates/board/            新工程的 bsp_board 模板
.claude/skills/esp32s3-bsp/ 组件开发规范（给 Claude Code 用，人也可以直接读）
```

## 版本

整个仓库统一版本号，按语义化版本打标签（`v0.2.0`、`v0.3.0`……），改动记录见 [CHANGELOG.md](CHANGELOG.md)。
接口不兼容的改动升次版本号（1.0 之前）或主版本号（1.0 之后）。
