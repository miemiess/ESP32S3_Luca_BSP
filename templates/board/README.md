# 板级模板（bsp_board）

新工程开始时把本目录的内容复制到工程根目录：

```text
你的工程/
├── components/bsp_board/        ← 本板的引脚表和装配，只在这里写引脚
│   ├── include/bsp_board_config.h   引脚、电气参数（改这里）
│   ├── include/bsp_board.h          业务代码唯一要 include 的头文件
│   ├── bsp_board.c                  按引脚表创建各驱动的句柄
│   └── CMakeLists.txt
└── main/idf_component.yml       ← 从 ESP32S3_Luca_BSP 引用要用的组件（版本锁定）
```

然后：

1. 改 `bsp_board_config.h` 的引脚；
2. 在 `main/idf_component.yml` 和 `components/bsp_board/idf_component.yml` 里删掉用不到的组件、加上需要的组件；
3. 在 `bsp_board.c` 里按需增删设备，`bsp_board.h` 里同步导出句柄。

业务代码通过 `bsp_board()` 拿到句柄，再调用各驱动的函数，例如：

```c
const bsp_board_t *board = bsp_board();
esp32s3_led_set(board->status_led, true);
ws2812_show(board->rgb, 0, 0, 255);
```

板子改版时：引脚变化只改 `bsp_board_config.h`；换芯片时改 `bsp_board.c` 和组件依赖。
