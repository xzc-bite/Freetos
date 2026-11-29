# 第 02 章 · 环境准备与第一个任务

> 一句话：先让两个任务在电脑上跑起来，看到 `[HELLO] Hello FreeRTOS!` 再谈别的。

## 本章你将学到

- 两条学习路线：零硬件的 PC 模拟器 / 真实 STM32 开发板；
- 仓库目录结构、每个文件是干什么的；
- 编译、运行、改参数的完整流程；
- 逐行读懂 `code/02_hello`，理解「创建任务」到「启动调度器」之间发生了什么。

---

## 1. 两条路线，任选一条

### 路线 A：PC 模拟器（推荐先走这条，零硬件）

**你需要**：Windows + MinGW-w64（提供 `gcc`）+ 可选 CMake。

本仓库已经自带一份 FreeRTOS Kernel V11.3.3 源码（`pc_sim/FreeRTOS-Kernel/`）和官方 Windows 移植层，**不用下载内核、不用装 IDE**。

两种编译方式任选：

```bat
REM 方式一：双击即可，最简单
cd pc_sim
build.bat

REM 方式二：CMake（跨平台、便于用 VS Code）
cd pc_sim
cmake -G "MinGW Makefiles" -B build
cmake --build build
```

生成的可执行文件在 `pc_sim/bin/`，直接运行：

```bat
cd pc_sim\bin
02_hello.exe
```

> `build.bat` 会自动扫描 `code/` 下所有含 `app_start.c` 的目录，每加一个实验就自动多生成一个 exe，**不用改构建脚本**。
> 想清掉编译产物：`build.bat clean`。

### 路线 B：STM32 开发板（学完后搬过去）

**你需要**：STM32F103/F407 等开发板 + STM32CubeMX + Keil / CubeIDE / CLion。

CubeMX 里要做的事：

1. 在 `Middleware → FREERTOS` 选 `CMSIS_V1` 或 `V2`，接口选 `FreeRTOS`；
2. 配置 `USART1`（115200，开全局中断）用于日志，配置 LED 引脚（默认 PC13）、按键（PA0）；
3. 需要一个周期中断时启用 `TIM2` 并勾选定时器中断；
4. **凡是会调用 FreeRTOS `FromISR` API 的中断，NVIC 优先级数值必须 ≥ 5**（例如 5），原因见 [06 章](06_interrupt_and_deferred.md)；
5. 生成代码后，把 `code/common/` 加入工程，在 `main.c` 的 `USER CODE BEGIN 2` 区域调用 `app_start()`；
6. 若用串口接收回调，在 `stm32fxxx_it.c` 对应 ISR 里加 `bsp_irq_timer_dispatch()` 等调用，细节见各 BSP 文件头部注释。

`FreeRTOSConfig.h` 在 STM32 上由 CubeMX 生成，逐条含义见 [17 章](17_freertosconfig.md)。

> 引脚不对？改 `code/common/bsp_board.h` 一个文件即可，其它代码不用动。

---

## 2. 目录结构

```
FreeRTOS-Tutorial/
├── README.md                 仓库首页（简介 / 路线 / 运行方式）
├── LICENSE                   MIT
├── .gitignore
├── docs/                     18 章教程 + 附录
├── code/
│   ├── common/               板级驱动，PC 与 STM32 共用同一套头文件
│   └── NN_xxx/               每章一个可运行实验（6 个固定文件）
├── pc_sim/
│   ├── FreeRTOS-Kernel/      官方内核源码（V11.3.3，含 LICENSE.md）
│   ├── sim_core.c/.h         模拟主板：时间轴、模拟中断、节拍补偿
│   ├── sim_bsp/              LED/按键/串口/定时中断 的 PC 实现
│   ├── sim_api.h             给 app_sim.c 用的剧本 API
│   ├── FreeRTOSConfig.h      PC 端内核配置
│   ├── CMakeLists.txt / build.bat
│   └── bin/                  生成的 exe（不入库）
└── tools/                    批量运行示例的小工具
```

**核心设计**：`code/common/*.h` 是「接口」，`code/common/*.c` 是 STM32 实现，`pc_sim/sim_bsp/*.c` 是 PC 实现。实验代码只 `#include "bsp_xxx.h"`，所以两边通用。

---

## 3. 逐行读懂 `code/02_hello`

### 3.1 可调参数：`app_config.h`

```c
#define LED_TASK_PRIORITY      ( tskIDLE_PRIORITY + 1 )  /* 数字越大越优先 */
#define LED_TASK_STACK_SIZE    ( configMINIMAL_STACK_SIZE )
#define LED_TASK_PERIOD_MS     500U

#define HELLO_TASK_PRIORITY    ( tskIDLE_PRIORITY + 2 )
#define HELLO_TASK_PERIOD_MS   1000U
```

把参数单独放一个头文件，是工程上的好习惯：改优先级/周期时不用翻代码。

### 3.2 入口：`app_start.c`

```c
ret = xTaskCreate( LedTask,                 /* 任务函数 */
                   LED_TASK_NAME,           /* 名字，调试时显示 */
                   LED_TASK_STACK_SIZE,    /* 栈深，单位是"字"不是字节 */
                   NULL,                   /* 传给任务的参数 */
                   LED_TASK_PRIORITY,      /* 优先级 */
                   &g_led_task );          /* 回写句柄，NULL 表示不需要 */
configASSERT( ret == pdPASS );            /* 创建失败通常是堆不够 */
```

三个必须记住的点：

1. `xTaskCreate()` 只是**创建**，任务还没开始跑；
2. 栈深单位是「字」：STM32（32 位）上 1 字 = 4 字节，PC 模拟器上 1 字 = 8 字节；
3. `app_start()` 运行在**调度器启动之前**，这里不能调用任何会阻塞的 API。

### 3.3 任务本体：`app_tasks.c`

```c
void LedTask( void * arg )
{
    ( void ) arg;                          /* 没用到参数，避免编译器警告 */

    for( ;; )                              /* ① 任务永不返回 */
    {
        bsp_led_toggle();
        BSP_LOG( "LED", "toggle" );
        vTaskDelay( pdMS_TO_TICKS( 500 ) );/* ② 干完活一定要阻塞，让出 CPU */
    }
}
```

① 任务函数**永远不能 `return`**。真要结束就 `vTaskDelete(NULL)`。
② 不阻塞的后果：同优先级和更低优先级任务永远拿不到 CPU。
③ `pdMS_TO_TICKS()` 把毫秒换成 tick，换芯片/改 `configTICK_RATE_HZ` 都不用改业务代码。

### 3.4 谁启动了调度器

在 STM32 上是 `osKernelStart()` / `vTaskStartScheduler()`（CubeMX 已生成）；在 PC 上是 `pc_sim/sim_main.c`：

```c
int main( void )
{
    sim_core_init();         /* 控制台、高精度计数器 */
    app_sim_setup();         /* 剧本：运行几秒、什么时候按键 */
    sim_core_start();        /* 启动模拟外设线程 */
    app_start();             /* ★ 和 STM32 上是同一个函数 */
    vTaskStartScheduler();   /* 从这里开始 CPU 交给 FreeRTOS */
    return 1;                /* 正常永远到不了这里 */
}
```

`vTaskStartScheduler()` 返回了？多半是堆不够，空闲任务或定时器守护任务没创建成功。

---

## 4. 运行与预期输出

```bat
cd pc_sim
build.bat
cd bin
02_hello.exe
```

```
==================================================================
 FreeRTOS PC Simulator   (Kernel V11.3.3, 1 tick = 1 ms)
==================================================================
[     0 ms][APP     ] 2 tasks created, waiting for scheduler to start...
[     2 ms][HELLO   ] task started, my name is "hello", priority=2
[     2 ms][HELLO   ] Hello FreeRTOS! count=1
[     2 ms][LED     ] task started, I blink the LED every 500 ms
[   502 ms][LED     ] OFF    [ ]
[  1002 ms][HELLO   ] Hello FreeRTOS! count=2
...
[SIM] 6000 ms (simulated) elapsed, simulation finished. Bye!
```

注意：`HELLO`（优先级 2）比 `LED`（优先级 1）先跑，这就是**抢占**。

> 时间戳单位是「模拟毫秒」，来自 `xTaskGetTickCount()`。模拟器会在设定时长后自动退出；想一直跑就把 `app_sim.c` 里的 `sim_set_run_seconds()` 改成 `0.0`，然后按 Ctrl+C。

---

## 5. 常见误区

| 误区 | 后果 / 正解 |
| --- | --- |
| 任务函数里写了 `return` | 未定义行为，常见现象是 HardFault。用 `vTaskDelete(NULL)` |
| 忘记 `vTaskDelay()` | 低优先级任务全部饿死，看起来像「程序卡住」 |
| 栈深当成字节数 | 给 128 以为是 128 字节，实际 STM32 上是 512 字节；反过来给太小会溢出 |
| 在 `app_start()` 里 `vTaskDelay()` | 调度器还没启动，会直接触发断言 |
| 不看 `xTaskCreate()` 返回值 | 堆不够时静默失败，现象是「任务没跑」 |
| 日志里写中文 | 串口助手/控制台编码不一致会乱码，用英文 |

---

## 6. 练习

1. 把 `HELLO_TASK_PRIORITY` 改成和 LED 一样，观察启动顺序有没有变化。
2. 把 `LED_TASK_PERIOD_MS` 改成 100，把 `app_sim.c` 的 `sim_set_run_seconds( 6.0 )` 改成 `3.0`，重新编译运行。
3. 加第三个任务 `IdleReportTask`，优先级设为 1，每 800ms 打印 `xPortGetFreeHeapSize()`（提示：`#include "FreeRTOS.h"` 后可直接用）。
4. 故意把 `LED_TASK_STACK_SIZE` 改成一个很小的值（比如 16），看看会发生什么；再改回来。
5. 思考：`configASSERT( ret == pdPASS )` 为什么比 `if (ret != pdPASS) { ... }` 更适合教学工程？

---

**小结**：一次典型的 FreeRTOS 程序 = **初始化外设 → 创建通信对象 → 创建任务 → 启动调度器**。任务就是一个「会自己睡觉的死循环」。

[上一章：为什么需要 RTOS](01_overview.md) · [下一章：任务与调度](03_tasks_and_scheduler.md)
