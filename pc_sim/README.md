# PC 模拟器说明（pc_sim）

这个目录让**没有开发板**的人也能跑真正的 FreeRTOS：它内置 FreeRTOS Kernel V11.3.3 和官方 Windows 移植层（`portable/MSVC-MingW`），并用普通 Windows 线程模拟 LED、按键、串口和定时器中断。

> 学习 FreeRTOS 时**不需要读**这个目录下的实现，只要会用它跑 `code/` 里的实验即可。想深入了解时再看。

---

## 快速开始

```bat
cd pc_sim
build.bat                 :: 一键编译所有实验 -> bin/*.exe
cd bin
02_hello.exe
```

或者用 CMake：

```bat
cd pc_sim
cmake -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug -B build
cmake --build build
```

清理：`build.bat clean`。

依赖：MinGW-w64 的 `gcc`、Windows 多媒体定时器库 `winmm`（脚本已自动链接）、可选 CMake。
`gcc` 版本 6.3.0 及以上均验证可用。

---

## 它模拟了什么

| 真实硬件 | PC 上的替代 |
| --- | --- |
| GPIO 上的 LED | 控制台打印 `ON [*]` / `OFF [ ]` |
| 按键 / EXTI | `sim_key_press_at()` 按剧本改变一个电平变量 |
| USART 接收中断 | `sim_uart_inject_at()` 逐字节触发模拟中断 |
| TIM2 周期中断 | 一个线程按模拟时间触发 `SIM_IRQ_TIMER` |
| SysTick 节拍 | 官方移植层的 Windows 定时器 + 本目录的节拍补偿 |

对应文件：

| 文件 | 作用 |
| --- | --- |
| `sim_api.h` | 实验的 `app_sim.c` 唯一需要包含的头文件 |
| `sim_main.c` | 入口，等价于 CubeMX 生成的 `main()` 骨架 |
| `sim_core.c/.h` | 模拟主板：时间轴、事件表、模拟中断、看门狗、节拍补偿 |
| `sim_bsp/*.c` | `code/common/*.h` 声明的 BSP 接口的 PC 实现 |
| `FreeRTOSConfig.h` | PC 端内核配置，逐条含义见 `docs/17_freertosconfig.md` |
| `FreeRTOS-Kernel/` | 官方内核源码（V11.3.3）+ 移植层 + heap_4 |
| `CMakeLists.txt` / `build.bat` | 自动发现 `code/*/app_start.c`，一个目录一个 exe |

### 一份代码两个平台的关键

```
code/02_hello/app_*.c  ──#include──►  code/common/bsp_led.h  （接口）
                                          │
                    ┌─────────────────────┴──────────────────────┐
                    ▼                                            ▼
      code/common/bsp_led.c                    pc_sim/sim_bsp/bsp_led.c
      （STM32 HAL 实现，真正翻转 GPIO）        （PC 实现，打印一行文字）
```

`app_sim.c` 是唯一只在 PC 上编译的文件；STM32 工程里不要加入它。

---

## 时间基准：为什么日志不会中途「卡住」

这是模拟器里一个容易被误认为 bug 的设计点，说明一下：

- 日志里的 `[xxxx ms]`、`vTaskDelay()`、剧本里的 `at_ms`，全部基于 **FreeRTOS 的 tick**（`configTICK_RATE_HZ = 1000`，1 tick = 1 模拟毫秒）；
- Windows 10/11 可能在进程运行几秒后把高精度定时器降频到约 15.6ms，导致官方移植层的节拍突然变慢约 16 倍；
- 为此 `sim_core.c` 里有一个**节拍补偿线程**：用不受定时器分辨率影响的 `QueryPerformanceCounter` 作基准，发现 tick 落后就补发一个系统节拍中断，保证「1 tick ≈ 1 毫秒」；
- 时间轴事件、模拟外设周期、自动退出时长都按 **模拟时间** 计算；看门狗另有一个真实时间上限作安全兜底，防止系统真卡死时进程永不退出。

所以 `sim_set_run_seconds(6.0)` 的意思是「跑满 6 秒模拟时间」，而不是墙上时钟的 6 秒。`sim_ms()` 返回的是**墙钟毫秒**，只用于诊断；写剧本请一律用 `at_ms` 的模拟时间语义。

---

## 添加自己的实验

1. 在 `code/` 下新建目录，例如 `code/20_my_demo/`；
2. 放好这 6 个文件：`app_config.h`、`app_start.h`、`app_start.c`、`app_tasks.h`、`app_tasks.c`、`app_sim.c`；
3. `app_start.c` 提供 `void app_start( void )`，`app_sim.c` 提供 `void app_sim_setup( void )`；
4. 重新运行 `build.bat` 或重新 `cmake -B build`（CMake 需要重新配置才能发现新目录）；
5. 可执行文件自动出现在 `bin/20_my_demo.exe`。

**不需要改任何构建脚本**：`CMakeLists.txt` 用 `GLOB_RECURSE` 扫描 `code/*/app_start.c`，`build.bat` 用 `for /d` 遍历目录。

---

## 排错

| 现象 | 处理 |
| --- | --- |
| `gcc was not found in PATH` | 安装 MinGW-w64 并把 `mingw64\bin` 加入 PATH |
| `undefined reference to vTaskDelay` | 检查 `FreeRTOSConfig.h` 里的 `INCLUDE_vTaskDelay`（是 `v` 不是 `x`） |
| `undefined reference to vApplicationGetIdleTaskMemory` | 打开 `configKERNEL_PROVIDED_STATIC_MEMORY = 1`，或自己实现两个静态内存回调 |
| `undefined reference to BSP_LOG` | `sim_bsp/*.c` 里漏了 `#include "bsp_debug.h"` |
| `vTaskStartScheduler() returned` | `configTOTAL_HEAP_SIZE` 太小，空闲任务/守护任务创建失败 |
| 加了新实验但没生成 exe | CMake 方式需要重新执行 `cmake -B build` 触发重新扫描 |
| 日志跑一半停住 | 确认使用的是本仓库自带的 `sim_core.c`（节拍补偿 + 按模拟时间退出） |
| 中文注释在控制台乱码 | 只影响注释显示；源码按 UTF-8 保存，打印字符串用英文 |

---

## 与 STM32 的差异

| | PC 模拟器 | STM32 |
| --- | --- | --- |
| 任务栈 | Windows 线程管理，无法检测溢出 | 内核管理，务必开 `configCHECK_FOR_STACK_OVERFLOW = 2` |
| tick 精度 | 近似（Windows 非实时） | 精确 |
| CPU 占用统计 | 相对参考值 | 更可信 |
| 中断优先级 | 无 | 必须 ≥ 5 才能调 `FromISR` API |
| `app_sim.c` | 编译 | **不编译** |

---

[返回仓库首页](../README.md) · [环境与第一个任务](../docs/02_setup_and_hello.md) · [配置项逐条](../docs/17_freertosconfig.md)
