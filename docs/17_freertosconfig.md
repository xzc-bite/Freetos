# 第 17 章 · FreeRTOSConfig.h 逐条讲解与移植到 STM32

> 一句话：这个文件是内核的「总开关」，改一行就能让某个 API 消失或让整个系统变个样。

## 本章你将学到

- 配置项的四大类：基础 / 对象开关 / 内存 / 调试；
- 本仓库 `pc_sim/FreeRTOSConfig.h` 每一段为什么这么设；
- CubeMX 生成 STM32 工程时该勾什么；
- 从 PC 模拟器把实验搬到板子上的完整清单；
- 改配置时最常见的编译/链接错误。

---

## 1. 四类配置项

### 1.1 基础调度

| 宏 | 本仓库值 | 含义 |
| --- | --- | --- |
| `configUSE_PREEMPTION` | 1 | 抢占式；0 = 合作式（几乎没人用） |
| `configUSE_TIME_SLICING` | 1 | 同优先级任务按 tick 轮转 |
| `configTICK_RATE_HZ` | 1000 | 1 tick = 1ms |
| `configMAX_PRIORITIES` | 32 | 可用优先级 0~31，数字越大越优先 |
| `configMINIMAL_STACK_SIZE` | 256 | 空闲任务等的默认栈（单位：字） |
| `configMAX_TASK_NAME_LEN` | 24 | 任务名最大长度（含 `\0`） |
| `configIDLE_SHOULD_YIELD` | 1 | 有同级任务就绪时空闲任务主动让出 |
| `configNUMBER_OF_CORES` | 1 | V11 的配置项；单核填 1 |
| `configTICK_TYPE_WIDTH_IN_BITS` | `TICK_TYPE_WIDTH_32_BITS` | tick 计数器位宽 |

### 1.2 内核对象开关（关掉能省 Flash/RAM）

| 宏 | 值 | 关掉的后果 |
| --- | --- | --- |
| `configUSE_MUTEXES` | 1 | `xSemaphoreCreateMutex()` 不可用 |
| `configUSE_RECURSIVE_MUTEXES` | 1 | 递归互斥量不可用 |
| `configUSE_COUNTING_SEMAPHORES` | 1 | 计数信号量不可用 |
| `configUSE_TASK_NOTIFICATIONS` | 1 | 所有通知 API 消失，[11 章](11_task_notifications.md) 跑不了 |
| `configTASK_NOTIFICATION_ARRAY_ENTRIES` | 1 | 每个任务的通知槽位数 |
| `configUSE_EVENT_GROUPS` | 1 | 事件组不可用 |
| `configUSE_TIMERS` | 1 | 软件定时器不可用 |
| `configTIMER_TASK_PRIORITY` | 31 | 守护任务优先级，通常设得较高 |
| `configTIMER_QUEUE_LENGTH` | 32 | 定时器命令队列长度，太小会丢命令 |
| `configUSE_QUEUE_SETS` | 1 | 队列集不可用 |
| `configUSE_STREAM_BUFFERS` | 1 | 流/消息缓冲区不可用 |
| `configUSE_CO_ROUTINES` | 0 | 协程，老技术，不用 |

还有一批 `INCLUDE_xxx`，控制**单个函数**是否被编译：

```c
#define INCLUDE_vTaskDelay                 1   /* vTaskDelay() 开关，注意是 v 不是 x */
#define INCLUDE_xTaskDelayUntil            1
#define INCLUDE_vTaskSuspend               1
#define INCLUDE_vTaskDelete                1
#define INCLUDE_eTaskGetState              1
#define INCLUDE_xTaskGetSchedulerState     1
#define INCLUDE_uxTaskGetStackHighWaterMark 1
#define INCLUDE_xTimerPendFunctionCall     1
```

> ⚠️ 常见坑：`vTaskDelay()` 的开关叫 `INCLUDE_vTaskDelay`，而 `xTaskDelayUntil()` 的开关叫 `INCLUDE_xTaskDelayUntil`。写错名字的现象是**编译通过、链接报 undefined reference**（本仓库初版就踩过这个坑，已修正）。

### 1.3 内存

| 宏 | 值 | 说明 |
| --- | --- | --- |
| `configTOTAL_HEAP_SIZE` | 4 MB（PC） | STM32F103C8T6 只有 20KB RAM，通常给 8~12KB |
| `configSUPPORT_DYNAMIC_ALLOCATION` | 1 | 允许 `xTaskCreate` |
| `configSUPPORT_STATIC_ALLOCATION` | 1 | 允许 `xTaskCreateStatic` |
| `configKERNEL_PROVIDED_STATIC_MEMORY` | 1 | V11 新特性：内核自带空闲/守护任务的静态内存回调 |
| `configUSE_MALLOC_FAILED_HOOK` | 1 | 分配失败时调 `vApplicationMallocFailedHook()` |
| `configCHECK_FOR_STACK_OVERFLOW` | 0（PC） | **STM32 上务必设 2** 并实现 `vApplicationStackOverflowHook()` |
| `configSTACK_DEPTH_TYPE` | `uint16_t` | 栈深参数的类型 |

### 1.4 调试与统计

| 宏 | 值 | 说明 |
| --- | --- | --- |
| `configUSE_TRACE_FACILITY` | 1 | `vTaskList()` 需要 |
| `configUSE_STATS_FORMATTING_FUNCTIONS` | 1 | 格式化输出需要 |
| `configGENERATE_RUN_TIME_STATS` | 1 | CPU 占用统计 |
| `portGET_RUN_TIME_COUNTER_VALUE()` | `sim_hrt_ticks()` | 高精度计数器；STM32 上接一个快定时器 |
| `configASSERT(x)` | 打印位置并停机 | 强烈建议一直开着 |

`configASSERT` 是新手最好的朋友：中断优先级设错、ISR 里调错 API、参数非法，它都会第一时间把文件名和行号打出来。

---

## 2. STM32CubeMX 里要勾什么

1. **Middleware → FREERTOS**：Interface 选 `CMSIS_V1` 或 `V2`（本教程的 `app_*.c` 直接用原生 FreeRTOS API，两者都能用）；
2. **Config parameters** 里确认：
   - `configTICK_RATE_HZ = 1000`；
   - `configMAX_PRIORITIES` 按需（建议 ≥ 8）；
   - `configTOTAL_HEAP_SIZE` 依据芯片 RAM（F103C8T6 建议 8~12KB，F407 可 20~40KB）；
   - `USE_MUTEXES / USE_COUNTING_SEMAPHORES / USE_TASK_NOTIFICATIONS / USE_EVENT_GROUPS / USE_TIMERS` 打开；
   - `configCHECK_FOR_STACK_OVERFLOW = 2`；
3. **NVIC**：把会调用 `FromISR` API 的中断（USART、TIM2、EXTI）优先级数值设为 **≥ 5**（数值越小优先级越高）；把 SysTick / PendSV 留给内核；
4. **时钟源**：FreeRTOS 默认用 SysTick，建议给 `HAL` 另选一个 TIM 作为时基（CubeMX 会提示）；
5. 生成代码后，把 `code/common/` 和某个 `code/NN_xxx/` 加入工程，在 `main.c` 的 `USER CODE BEGIN 2` 调用 `app_start()`；**不要**把 `app_sim.c` 加进 STM32 工程（它是 PC 剧本）。

---

## 3. 从 PC 搬代码到板子的检查清单

| 步骤 | 说明 |
| --- | --- |
| ✅ 复制文件 | `code/common/`（STM32 版 BSP）+ 实验目录里除 `app_sim.c` 外的五个文件 |
| ✅ 加头文件路径 | `code/common/`、实验目录 |
| ✅ 串口 | 按 `bsp_board.h` 配置 USART1 与中断，115200 |
| ✅ 引脚 | LED / 按键按板子改 `bsp_board.h` |
| ✅ 周期中断 | 用到 `bsp_irq_timer` 的实验要启用 TIM2 中断，并在 `TIM2_IRQHandler()` 加 `bsp_irq_timer_dispatch()` |
| ✅ 串口接收 | 用到 `bsp_uart` 的实验要开 USART1 全局中断 |
| ✅ 调用入口 | `main.c` 的 `USER CODE 2` 里 `app_start();` |
| ✅ 调堆 | 先用 `xPortGetFreeHeapSize()` 看剩余，不够就调大 |
| ✅ 调栈 | 打开栈溢出钩子，跑最坏路径 |
| ✅ 关掉调试宏 | 量产版本关掉 `configUSE_STATS_FORMATTING_FUNCTIONS` 等 |

---

## 4. 常见报错速查

| 报错 / 现象 | 原因 |
| --- | --- |
| `undefined reference to vTaskDelay` | `INCLUDE_vTaskDelay` 没定义或写成了 `INCLUDE_xTaskDelay` |
| `undefined reference to vApplicationGetIdleTaskMemory` | 开了静态分配但没提供回调；设 `configKERNEL_PROVIDED_STATIC_MEMORY = 1` 或自己实现 |
| `vTaskStartScheduler()` 返回了 | 堆不够，空闲任务/守护任务创建失败 |
| 编译报 `xSemaphoreCreateMutex` 未定义 | `configUSE_MUTEXES = 0` |
| 编译报 `xTaskNotify` 未定义 | `configUSE_TASK_NOTIFICATIONS = 0` |
| 定时器不响 | 忘了 `xTimerStart()`，或 `configUSE_TIMERS = 0` |
| `configASSERT` 在队列 API 里触发 | ISR 里用了非 FromISR 版本，或 NVIC 优先级数值 < 5 |
| 中文日志乱码 | 串口助手编码；把字符串换成英文 |

---

## 5. 常见误区

| 误区 | 正解 |
| --- | --- |
| 直接把 PC 的 `FreeRTOSConfig.h` 拷到 STM32 | 4MB 堆在 20KB RAM 的芯片上直接编译失败；两边要分别配置 |
| 为了省空间关掉一堆 `INCLUDE_xxx` | 结果某章示例链接失败；按需裁剪，改完要全量编译 |
| `configMAX_PRIORITIES` 越大越好 | 大了会增加内核查表开销；实际用几层就给几层 |
| 量产也开着运行时统计 | 占一个硬件定时器 + 增大代码体积 |
| 以为 CubeMX 生成的配置一定和教程一致 | 一定要逐项对照，尤其是 tick 频率、堆大小、中断优先级 |

---

## 6. 练习

1. 把 `configUSE_TIME_SLICING` 改成 0，重跑 `code/03_task_states`，观察同优先级任务的日志顺序。
2. 把 `configUSE_PREEMPTION` 改成 0，重跑 `code/02_hello`，解释现象。
3. 把 `configMAX_PRIORITIES` 改成 5，编译 `code/12_sw_timer`（守护任务优先级 31 会怎样？）。
4. 把 `configTOTAL_HEAP_SIZE` 调成 8KB，找出哪个示例最先失败。
5. 在 STM32 上把 `configCHECK_FOR_STACK_OVERFLOW` 设成 2，实现 `vApplicationStackOverflowHook()` 点亮 LED。
6. 思考：为什么 `configASSERT` 在量产版本里通常也建议保留（或换成安全停机）？

---

**小结**：配置文件决定内核的「形状」。改之前先想清楚改的是调度、对象、内存还是调试；改之后一定**全量重新编译并跑一遍所有示例**。

[上一章：调试与性能统计](16_debug_and_stats.md) · [下一章：误区总表与自测](18_pitfalls_and_exercises.md)
