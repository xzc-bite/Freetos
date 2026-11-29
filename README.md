# FreeRTOS 零基础教程 · 从点灯到机器人控制

![FreeRTOS](https://img.shields.io/badge/FreeRTOS-V11.3.3-00A0E9?style=flat-square)
![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20STM32-blue?style=flat-square)
![Language](https://img.shields.io/badge/language-C99%20%7C%20Markdown-orange?style=flat-square)
![Chapters](https://img.shields.io/badge/chapters-18-green?style=flat-square)
![Examples](https://img.shields.io/badge/runnable%20examples-15-brightgreen?style=flat-square)
![License](https://img.shields.io/badge/license-MIT-lightgrey?style=flat-square)

**一套面向「具身智能 / 机器人方向 + 电子设计竞赛」大学生的 FreeRTOS 系统教程：18 章文档、15 个零硬件可运行示例、同一套代码可搬到 STM32。**

不需要开发板，Windows 上双击一个批处理就能看到真正的 FreeRTOS 内核在跑；学完可以把 `app_*.c` 原样搬进 CubeMX 工程，接上 LED、按键、串口、IMU 和电机。

---

## ✨ 项目特色

| | |
| --- | --- |
| 🧱 **零基础友好** | 从「为什么 `while(1)` 不够用」讲起，每个概念先给生活类比再给代码 |
| 🖥️ **零硬件可跑** | 内置 FreeRTOS Kernel V11.3.3 + 官方 Windows 移植层，PC 上模拟 LED / 按键 / 串口 / 定时中断 |
| 🔁 **一份代码两个平台** | `app_*.c` 在 PC 模拟器和 STM32 上是**同一份文件**，靠 BSP 层隔离硬件差异 |
| 📐 **固定文件结构** | 每个实验都是 `app_config.h` / `app_start.*` / `app_tasks.*` / `app_sim.c`，看一个就会看全部 |
| 🧪 **强调「看得到」** | 优先级反转、时间漂移、队列溢出、竞态、看门狗超时……全部用日志把现象打出来 |
| ⚠️ **每章都有误区表** | 汇总电赛调试、面试、考研机试里最容易翻车的点 |
| 🤖 **落到真实场景** | 第 15 章给出「采样 → 融合 → 决策 → 执行」的机器人控制流水线骨架 |
| 📝 **注释通俗、字符串统一英文** | 避免 Keil / 串口助手编码乱码，注释全中文 |

---

## 👥 适合谁

- 想做**机器人 / 具身智能**、需要把多个传感器和执行器组织成多任务系统的本科生；
- 备战**电子设计竞赛 / 智能车 / 机器人竞赛**，想从裸机升级到 RTOS 的同学；
- 学过 C 语言和单片机，但没接触过 RTOS、不清楚「队列和信号量有什么区别」的新手；
- 需要一份**结构清晰、能直接展示**的课程设计 / 开源作品。

前置知识：C 语言基础（函数、指针、结构体）、一点点单片机概念（GPIO、中断）。不需要操作系统基础。

---

## 🗺️ 学习路线

```
  ┌── 入门 ──────────────────────────────────────────────┐
  │  01 为什么需要 RTOS → 02 环境 + 第一个任务 → 03 任务与调度 │
  └───────────────────────────────────────────────────────┘
                          ↓
  ┌── 基本功 ────────────────────────────────────────────┐
  │  04 延时与轮询 → 05 精确周期 → 06 中断与延迟处理          │
  └───────────────────────────────────────────────────────┘
                          ↓
  ┌── 通信与同步 ─────────────────────────────────────────┐
  │  07 队列 · 08 信号量 · 09 互斥量 · 10 事件组 · 11 任务通知 │
  └───────────────────────────────────────────────────────┘
                          ↓
  ┌── 进阶 ──────────────────────────────────────────────┐
  │  12 软件定时器 · 13 内存管理 · 14 优先级与同步设计         │
  └───────────────────────────────────────────────────────┘
                          ↓
  ┌── 实战 ──────────────────────────────────────────────┐
  │  15 综合项目：避障小车多任务流水线                        │
  └───────────────────────────────────────────────────────┘
                          ↓
  ┌── 工程化 ────────────────────────────────────────────┐
  │  16 调试与性能统计 · 17 FreeRTOSConfig.h · 18 误区与自测   │
  └───────────────────────────────────────────────────────┘
```

👉 完整章节索引见 **[docs/README.md](docs/README.md)**，术语与 API 速查见 **[docs/APPENDIX.md](docs/APPENDIX.md)**。

**建议节奏**：每章 ① 读文档 → ② 跑示例 → ③ 改一个参数看日志变化 → ④ 做练习。学完第 11 章就可以直接上手第 15 章项目。

---

## 📁 目录结构

```
FreeRTOS-Tutorial/
├── README.md                 ← 你正在看的文件
├── LICENSE                     MIT 许可
├── .gitignore                  忽略 build/ bin/ 等产物
├── docs/                       18 章教程 + 附录
│   ├── README.md               章节索引与学习路线
│   ├── 01_overview.md          为什么需要 RTOS
│   ├── 02_setup_and_hello.md   环境准备与第一个任务
│   ├── ...
│   ├── 18_pitfalls_and_exercises.md
│   └── APPENDIX.md             术语表 / API 速查 / 参考资料
├── code/
│   ├── common/                 板级驱动头文件 + STM32 实现
│   │   ├── bsp_board.h         引脚配置（换板子只改这里）
│   │   ├── bsp_led.*  bsp_key.*
│   │   ├── bsp_uart.*  bsp_irq_timer.*  bsp_debug.*
│   │   └── ...
│   └── NN_xxx/                 每章一个实验，固定「6 个文件」
│       ├── app_config.h        所有可调参数
│       ├── app_start.h / .c    入口：创建任务与通信对象
│       ├── app_tasks.h / .c    任务函数本体
│       └── app_sim.c           PC 剧本（STM32 工程不要加）
├── pc_sim/                     PC 模拟器
│   ├── FreeRTOS-Kernel/        官方内核 V11.3.3（含 LICENSE.md）
│   ├── sim_core.c / .h         模拟主板：时间轴、模拟中断、节拍补偿
│   ├── sim_bsp/                LED / 按键 / 串口 / 定时中断 的 PC 实现
│   ├── sim_api.h / sim_main.c  剧本 API 与入口
│   ├── FreeRTOSConfig.h        PC 端内核配置
│   ├── CMakeLists.txt          自动发现 code/ 下所有实验
│   ├── build.bat               一键编译（Windows + MinGW）
│   ├── README.md               模拟器原理与排错
│   └── bin/                    生成的 exe（不入库）
└── tools/
    ├── README.md
    └── run_examples.py         批量运行 / 保存日志的小工具
```

---

## 🔧 环境准备

### 路线 A：PC 模拟器（零硬件，推荐先走）

| 项目 | 要求 |
| --- | --- |
| 操作系统 | Windows 10 / 11 |
| 编译器 | MinGW-w64（提供 `gcc`，建议 8.0 以上；本仓库在 6.3.0 上也验证通过） |
| 构建工具 | 可选 CMake 3.10+（不用 CMake 时直接 `build.bat`） |
| Python | 可选 3.8+（只用于 `tools/run_examples.py`） |
| 其它 | 无需开发板、无需 IDE、无需下载 FreeRTOS 内核 |

验证工具链：

```bat
gcc --version
cmake --version     :: 可选
```

> MinGW-w64 安装后请把 `...\mingw64\bin` 加入 PATH。CMake 用户选择生成器 `MinGW Makefiles`。

### 路线 B：STM32 开发板

| 项目 | 要求 |
| --- | --- |
| 开发板 | STM32F103C8T6（Blue Pill）/ F407 等，默认引脚见 `code/common/bsp_board.h` |
| 工具 | STM32CubeMX + Keil MDK / STM32CubeIDE / CLion |
| 外设 | USART1（115200 + 全局中断）、LED（PC13）、按键（PA0）、可选 TIM2 中断 |
| 关键设置 | 会调用 `FromISR` API 的中断，NVIC 优先级数值必须 **≥ 5** |

详细步骤见 **[docs/02_setup_and_hello.md](docs/02_setup_and_hello.md)** 与 **[docs/17_freertosconfig.md](docs/17_freertosconfig.md)**。

---

## ▶️ 运行方式

### 1. 一键编译全部示例

```bat
cd pc_sim
build.bat
```

脚本会自动扫描 `code/*/app_start.c`，**每加一个实验就自动多生成一个 exe**，不需要修改构建脚本。产物在 `pc_sim/bin/`。

### 2. 用 CMake（推荐 VS Code 用户）

```bat
cd pc_sim
cmake -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug -B build
cmake --build build
```

### 3. 运行单个示例

```bat
cd pc_sim\bin
02_hello.exe
05_delay_until.exe
15_robot_controller.exe
```

每个示例会在设定时长后自动退出（日志末尾 `[SIM] ... simulation finished. Bye!`）。想一直运行，把对应 `app_sim.c` 里的 `sim_set_run_seconds( x )` 改成 `0.0`，然后按 `Ctrl+C`。

### 4. 批量运行并保存日志

```bat
python tools\run_examples.py            :: 依次运行全部示例
python tools\run_examples.py 07 09      :: 只跑编号 07 和 09
python tools\run_examples.py --list     :: 列出所有可用示例
```

日志会写到 `logs/`（已被 `.gitignore` 忽略）。

### 5. 清理

```bat
cd pc_sim
build.bat clean
```

---

## 📚 章节与示例对照表

| 章 | 主题 | 示例目录 | 章 | 主题 | 示例目录 |
| --- | --- | --- | --- | --- | --- |
| [01](docs/01_overview.md) | 为什么需要 RTOS | — | [10](docs/10_event_groups.md) | 事件组 | `code/10_event_groups` |
| [02](docs/02_setup_and_hello.md) | 环境 + 第一个任务 | `code/02_hello` | [11](docs/11_task_notifications.md) | 任务通知 | `code/11_task_notify` |
| [03](docs/03_tasks_and_scheduler.md) | 任务与调度 | `code/03_task_states` | [12](docs/12_software_timers.md) | 软件定时器 | `code/12_sw_timer` |
| [04](docs/04_delay_and_polling.md) | 延时与轮询 | `code/04_key_polling` | [13](docs/13_memory_management.md) | 内存管理 | `code/13_memory_heap` |
| [05](docs/05_periodic_timing.md) | 精确周期 | `code/05_delay_until` | [14](docs/14_priority_and_sync_design.md) | 优先级与同步设计 | `code/14_critical_section` |
| [06](docs/06_interrupt_and_deferred.md) | 中断与延迟处理 | `code/06_isr_deferred` | [15](docs/15_robot_project.md) | 综合项目 | `code/15_robot_controller` |
| [07](docs/07_queue.md) | 队列 | `code/07_queue_imu` | [16](docs/16_debug_and_stats.md) | 调试与统计 | `code/16_runtime_stats` |
| [08](docs/08_semaphore.md) | 信号量 | `code/08_semaphore_key` | [17](docs/17_freertosconfig.md) | 配置项逐条 | — |
| [09](docs/09_mutex.md) | 互斥量 | `code/09_mutex_priority_inversion` | [18](docs/18_pitfalls_and_exercises.md) | 误区与自测 | — |

---

## 🔌 把示例搬到 STM32（三步）

1. **复制代码**：`code/common/`（STM32 版本 BSP）+ 目标实验目录中除 `app_sim.c` 之外的五个文件；
2. **CubeMX 配置**：启用 FREERTOS、USART1（+中断）、LED / 按键 GPIO、用到周期中断时启用 TIM2；中断优先级数值 ≥ 5；
3. **调用入口**：在 `main.c` 的 `/* USER CODE BEGIN 2 */` 里加 `#include "app_start.h"` 和 `app_start();`。

`app_start.c`、`app_tasks.c` **一个字都不用改**。这就是把硬件差异隔离在 BSP 层的好处。完整清单见 [docs/17_freertosconfig.md](docs/17_freertosconfig.md)。

---

## 🌟 适合 GitHub 展示的说明

这个仓库按「能被直接 Star / Fork / 用作课程作业」的标准组织：

- **首页即说明书**：项目简介、徽章、学习路线图、目录树、运行命令、章节对照表齐全，访客 30 秒能看懂；
- **每个示例都能一键跑**：无需硬件， reviewer 只要 `build.bat` + 运行 exe 就能验证，不是「只有文档的 PPT 项目」；
- **有真实输出可截图**：优先级反转的 `551 ms → 300 ms`、周期漂移的 `120 ms vs 100 ms`、队列溢出计数、看门狗报警，都是很适合放进 README / 展示 PPT 的对比数据；
- **结构一致、可 diff**：15 个实验都是同样的 6 文件结构，方便对照学习，也方便 CI 批量构建；
- **工程规范**：MIT 许可、`.gitignore`、英文字符串 + 中文注释、自动发现实验的构建脚本、附录 API 速查表；
- **可展示的进阶项**：把 `code/15_robot_controller` 的输出录成 GIF、贴一张流水线架构图、附一张真实小车照片，效果会更好。

建议的截图 / 演示顺序：

1. `02_hello.exe` —— 两个任务交替打印（说明抢占）；
2. `05_delay_until.exe` —— SUMMARY 两行对比（说明周期漂移）；
3. `09_mutex_priority_inversion.exe` —— 两轮等待时间对比（说明优先级反转）；
4. `15_robot_controller.exe` —— 完整流水线 + 看门狗报警（说明综合能力）。

---

## ❓ 常见问题

**Q：没有开发板能学吗？**
能。全部 15 个示例都在 PC 模拟器上跑通，内核是真正的 FreeRTOS V11.3.3。

**Q：编译报 `gcc 不是内部或外部命令`？**
MinGW-w64 没装或没加 PATH。装好后 `gcc --version` 能显示版本即可。

**Q：链接报 `undefined reference to vTaskDelay`？**
`INCLUDE_vTaskDelay` 没打开（注意是 `v` 不是 `x`）。见 [docs/17](docs/17_freertosconfig.md)。

**Q：日志跑几秒就停了？**
每个示例有自动退出时长；改 `app_sim.c` 里的 `sim_set_run_seconds()`。模拟器的时间基准和运行时长说明见 `pc_sim/README.md`。

**Q：中文注释会不会乱码？**
注释只给人和编译器看；源码按 UTF-8 保存即可。打印出来的字符串一律英文，避免串口助手/控制台编码问题。

**Q：可以放到自己的课程设计里吗？**
可以，MIT 许可允许自由使用、修改、再发布，保留版权声明即可。第三方内核部分遵循其自带的 `LICENSE.md`。

---

## 📄 许可

- 本教程文档与示例代码：**MIT**，见 [LICENSE](LICENSE)
- `pc_sim/FreeRTOS-Kernel/`：FreeRTOS Kernel V11.3.3，MIT，见该目录 `LICENSE.md`

---

<div align="center">

**如果这套教程帮到了你，欢迎点个 ⭐ Star，也欢迎提 Issue / PR 补充新的实验。**

[📖 开始学习：docs/README.md](docs/README.md) · [📋 API 速查](docs/APPENDIX.md) · [⚙️ 模拟器说明](pc_sim/README.md)

</div>
