# 第 16 章 · 调试与性能统计

> 一句话：FreeRTOS 自带「体检报告」——任务在干什么、谁占着 CPU、栈还剩多少，别靠猜。

## 本章你将学到

- `vTaskList()` 看懂任务状态表；
- `vTaskGetRunTimeStats()` 看 CPU 占用；
- `uxTaskGetStackHighWaterMark()` 定栈大小；
- 用空闲任务钩子估算 CPU 空闲比例；
- 常见故障的定位流程；
- 这些功能需要打开哪些配置宏。

---

## 1. 打开调试功能需要哪些宏

`pc_sim/FreeRTOSConfig.h` 里已经配好：

```c
#define configUSE_TRACE_FACILITY             1   /* vTaskList 需要 */
#define configUSE_STATS_FORMATTING_FUNCTIONS 1   /* 格式化成表格需要 */
#define configGENERATE_RUN_TIME_STATS        1   /* CPU 占用统计需要 */
#define configRUN_TIME_COUNTER_TYPE          unsigned long long
#define portGET_RUN_TIME_COUNTER_VALUE()     sim_hrt_ticks()   /* 高精度计数器 */
#define portCONFIGURE_TIMER_FOR_RUN_TIME_STATS()  do {} while(0)
#define INCLUDE_uxTaskGetStackHighWaterMark  1
```

在 STM32 上，`portGET_RUN_TIME_COUNTER_VALUE()` 通常接到一个**比 tick 快 10~100 倍**的硬件定时器（比如 TIM3，不分频），否则统计分辨率不够。这是移植时最容易漏的一步。

> 这些功能会增大代码体积、占用一个定时器，**只在调试版本打开**，量产时关掉。

---

## 2. `vTaskList()`：任务状态表

```c
char buf[ 1024 ];
vTaskList( buf );
sim_print( "%s", buf );
```

输出示例（本教程 `code/16_runtime_stats` 的真实输出）：

```
stats                   B   2   253   3
worker                  B   2   253   3
busy                    B   3   253   2
Tmr Svc                 B   31  253   5
IDLE                    R   0   253   4
```

列的顺序：**任务名 / 状态 / 优先级 / 剩余栈(字) / 任务编号**。

状态字母：

| 字母 | 状态 |
| --- | --- |
| `R` | Running 运行 |
| `B` | Blocked 阻塞 |
| `S` | Suspended 挂起 |
| `D` | Deleted 已删除（等待空闲任务回收） |
| `R` 在 Ready 时也显示为 `R` | 需要结合优先级判断 |

`vTaskList()` 内部会短暂挂起调度器，别在高频循环里调用；缓冲区要够大（任务多时给 512~2048 字节）。

---

## 3. `vTaskGetRunTimeStats()`：谁在吃 CPU

```c
char buf[ 1024 ];
vTaskGetRunTimeStats( buf );
```

```
stats                  14809       <1%
IDLE                   56180645    93%
worker                 16386       <1%
busy                   4099880     6%
Tmr Svc                8095       <1%
```

左边是累计的高精度计数器值，右边是占比。**看趋势，别看绝对值**：在 Windows 模拟器上，进程外还有别的程序在跑，百分比只是相对参考。

典型判断：

- `IDLE` 占比很高（>80%）→ CPU 很闲，系统有余量；
- 某个任务长期占 90%+ → 多半是写了不带阻塞的死循环（回看 [04 章](04_delay_and_polling.md)）；
- `IDLE` 接近 0 → 系统过载，需要降频/简化任务。

---

## 4. 栈高水位

```c
UBaseType_t left = uxTaskGetStackHighWaterMark( NULL );   /* NULL = 自己 */
```

返回「历史上剩余栈最少还剩多少个字」。数值越接近 0 越危险。

实用做法：

1. 先把栈给大一点，跑完**最坏路径**（包括打印浮点、深层调用、中断嵌套）；
2. 读 HighWaterMark，把栈缩到仍留 20%~30% 余量；
3. 在 STM32 上打开 `configCHECK_FOR_STACK_OVERFLOW = 2` 和 `vApplicationStackOverflowHook()` 兜底。

> PC 模拟器的任务栈由 Windows 管理，所以这里返回的数值只作演示；真实数值请在板子上测。

---

## 5. 空闲任务钩子估算空闲率

```c
/* 模拟器提供的注册接口 */
void app_idle_hook( void ) { g_idle_loops++; }

/* app_sim.c */
sim_set_idle_hook( app_idle_hook );
```

空闲任务每循环一次就调一次钩子。比较两段时间内 `g_idle_loops` 的**增量**：增量大 = CPU 闲；突然变小 = 有任务开始霸占 CPU。这个方法不需要额外定时器，很适合资源紧张的板子。

钩子里的规矩和定时器回调一样：**极短、不阻塞**。

---

## 6. 动手跑一跑：`code/16_runtime_stats`

```
cd pc_sim && build.bat && cd bin && 16_runtime_stats.exe
```

`StatsTask` 每 2 秒打印一次四段信息；`BusyTask` 每 3 秒故意空转 400ms，你会看到某一次统计里 `busy` 的占比明显上升。

---

## 7. 故障定位流程（打印出来贴桌上）

```
程序看起来卡住
  ├─ 1. vTaskList()：谁一直是 R？ → 多半是没阻塞的死循环 / 临界区里阻塞
  ├─ 2. 有没有任务停在 B 且永远不醒？ → 检查等的对象是否真的被 give/set
  ├─ 3. IDLE 还在跑吗？ → 不在 = 高优先级任务霸占；在 = 只是某些任务没被唤醒
  ├─ 4. xPortGetFreeHeapSize() 是不是见底？ → 见 [13 章]
  ├─ 5. uxTaskGetStackHighWaterMark() 是否接近 0？ → 栈溢出
  └─ 6. configASSERT 是否触发？ → 看中断优先级 / 是否用了错误的 API 版本

偶发 HardFault
  ├─ NVIC 优先级数值是否 >= 5 且用了 FromISR？（[06 章]）
  ├─ ISR 里是否调了非 FromISR API？
  ├─ 队列里是否放了已失效的指针？（[07 章]）
  └─ 栈是否溢出？
```

还有几个低成本的好习惯：

- 每个任务创建后 `configASSERT( ret == pdPASS )`；
- 打开 `configUSE_MALLOC_FAILED_HOOK`，失败时点灯；
- 关键状态用 `BSP_LOG` 打时间戳，比断点更不容易改变时序；
- 用 `xTaskGetTickCount()` 打点测最坏执行时间（WCET）。

---

## 8. 常见误区

| 误区 | 正解 |
| --- | --- |
| 调试宏在量产版本也全开 | 增大代码体积、占定时器，发布前关掉 |
| 运行时统计计数器用系统 tick | 分辨率不够；要用快 10~100 倍的定时器 |
| 在 1ms 任务里调 `vTaskList()` | 它会挂起调度器并做字符串格式化，很慢 |
| 只看一次 HighWaterMark | 必须覆盖最坏路径 |
| 把 Windows 模拟器的 CPU 百分比当真值 | 只看相对趋势 |
| 用断点调试时序问题 | 断点本身改变了时序；用带时间戳的日志 |

---

## 9. 练习

1. 把 `BUSY_HOLD_MS` 改成 1500，看两次统计里 `busy` 占比的变化。
2. 在 `StatsTask` 里再加一个任务的栈水位（`xTaskGetHandle("IDLE")`），看看空闲任务剩多少栈。
3. 故意让 `WorkerTask` 不 `vTaskDelay()`，用 `vTaskList()` 找出「谁一直是 R」。
4. 给 `LogTask`（[15 章](15_robot_project.md)）加上 `vTaskList()`，每 5 秒打印一次任务表。
5. 把 `configGENERATE_RUN_TIME_STATS` 改成 0 重新编译，看看哪些代码会报错，理解配置项之间的依赖。
6. 思考：为什么「空闲任务还在跑」能直接排除「高优先级任务霸占 CPU」这种情况？

---

**小结**：`vTaskList` 看状态、`RunTimeStats` 看占用、`HighWaterMark` 看栈、`MinimumEverFreeHeap` 看堆。四个数一摆，多数问题不用猜。

[上一章：综合项目](15_robot_project.md) · [下一章：FreeRTOSConfig.h 逐条](17_freertosconfig.md)
