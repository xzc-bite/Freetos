# 第 06 章 · 中断与任务：把重活搬出 ISR

> 一句话：中断里只做三件事——清标志、取数据、发通知；剩下全部交给任务。

## 本章你将学到

- 为什么 ISR 里不能 `printf`、不能 `vTaskDelay`、不能拿互斥量；
- `FromISR` 系列 API 与 `xHigherPriorityTaskWoken` 的完整套路；
- `portYIELD_FROM_ISR()` 在本教程 BSP 里是怎么被封装的；
- Cortex-M 中断优先级与 `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY`；
- 临界区的正确用法。

---

## 1. 为什么 ISR 要短

中断打断了正常执行流，在它运行期间：

- 其它同级/低级中断可能被屏蔽；
- 所有任务都停着；
- 很多 RTOS API 会「阻塞」，而**中断没有任务上下文，根本没法阻塞**。

所以一条铁律：

| ISR 里能做 | ISR 里不能做 |
| --- | --- |
| 清中断标志、读一个字节/一个寄存器 | `printf` / `BSP_LOG`（太慢） |
| 调用带 `FromISR` 后缀的 API | `vTaskDelay`、`xSemaphoreTake`、队列的普通版 |
| 给任务发通知 / 信号量 / 写队列 | `pvPortMalloc`、浮点运算、复杂滤波 |
| 置一个 `volatile` 标志 | 拿互斥量（互斥量有优先级继承，属于任务概念） |

正确的结构叫「**延迟中断处理 (Deferred Interrupt Processing)**」：

```
硬件中断  ──(只发一个通知，几微秒)──►  高优先级任务  ──(慢慢处理)──►  完成
```

---

## 2. FromISR 与 xHigherPriorityTaskWoken

所有 `FromISR` API 都多出一个参数 `BaseType_t *pxHigherPriorityTaskWoken`：

```c
BaseType_t woken = pdFALSE;

/* 如果这次操作唤醒了一个比当前运行任务优先级更高的任务，
 * 内核会把 woken 置成 pdTRUE */
vTaskNotifyGiveFromISR( g_handler_task, &woken );

/* 退出中断前把它交给移植层：需要的话立刻切换任务，不等下一个 tick */
portYIELD_FROM_ISR( woken );
```

**在本教程里**，为了让同一份 `app_*.c` 同时跑在 STM32 和 PC 模拟器上，BSP 把「切换」这件事收走了：中断钩子**返回 `woken`**，由 BSP 统一去调用 `portYIELD_FROM_ISR()`。

```c
/* app_tasks.c —— 中断钩子 */
BaseType_t app_timer_isr( void )
{
    BaseType_t woken = pdFALSE;
    ...
    vTaskNotifyGiveFromISR( g_handler_task, &woken );
    return woken;              /* ← 相当于 portYIELD_FROM_ISR(woken) */
}

/* app_start.c —— 注册钩子 */
bsp_irq_timer_start( 50, app_timer_isr );
```

STM32 端 `code/common/bsp_irq_timer.c` 的 `bsp_irq_timer_dispatch()` 会做这件事件；PC 端 `pc_sim/sim_bsp/bsp_irq_timer.c` 也会做。所以**实验代码一行都不用改**。

---

## 3. Cortex-M 的中断优先级坑（STM32 必看）

`FromISR` API 依赖内核的临界区（关中断）来保证原子性。因此 FreeRTOS 规定：

> **只有优先级数值 ≥ `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY` 的中断，才可以调用 `FromISR` API。**

CubeMX 默认该值是 **5**，所以：

| 中断 | NVIC 抢占优先级（数值） | 能调 FromISR？ |
| --- | --- | --- |
| 按键 EXTI | 5 | ✅ 可以 |
| USART1 接收 | 5 | ✅ 可以 |
| TIM2 周期中断 | 5 | ✅ 可以 |
| 紧急停机 EXTI | 0~4 | ❌ 不行，但可以做纯硬件操作 |

数值越小优先级越高，这一点和任务优先级**相反**，特别容易搞混。设错了通常表现为「偶尔莫名 HardFault」或 `configASSERT` 失败。

---

## 4. 临界区

任务里要读一段被 ISR 改写的共享数据，可以用临界区短暂关中断：

```c
taskENTER_CRITICAL();
snapshot = g_irq_count;      /* 只有一两条语句 */
taskEXIT_CRITICAL();
```

规则：

- 必须**成对**调用，可以嵌套；
- 里面越短越好，**绝对不能调用会阻塞的 API**；
- 只保护「任务与中断之间」或「任务与任务之间」的极短数据；
- 稍长的共享资源访问请用互斥量（[09 章](09_mutex.md)）或挂起调度器（[14 章](14_priority_and_sync_design.md)）。

---

## 5. 动手跑一跑：`code/06_isr_deferred`

```
cd pc_sim && build.bat && cd bin && 06_isr_deferred.exe
```

- 50Hz 模拟硬件定时器中断（每 20ms 一次）；
- ISR 每 25 次中断（=500ms）用 `vTaskNotifyGiveFromISR()` 通知一次 `HANDLER`；
- `HANDLER`（优先级 5）平时阻塞在 `ulTaskNotifyTake(pdTRUE, portMAX_DELAY)`，被唤醒后才打印、干活；
- `REPORT`（优先级 1）每秒在临界区里读一次中断计数。

```
[   463 ms][HANDLER] deferred job #1 done, irq_count=25
[  1002 ms][REPORT ] 1 second passed: 53 IRQs, 2 notifications sent
[  5003 ms][HANDLER] deferred job #10 done, irq_count=250
[  5014 ms][REPORT ] 1 second passed: 250 IRQs, 10 notifications sent
```

`ulTaskNotifyTake(pdTRUE, portMAX_DELAY)` 里的 `pdTRUE` 表示「取到后把通知计数清零」，`portMAX_DELAY` 表示「没通知就永远等、一点 CPU 都不占」。

---

## 6. 常见误区

| 误区 | 后果 / 正解 |
| --- | --- |
| 在 ISR 里 `BSP_LOG()` 调试 | 115200 波特率下一行日志约 3.5ms，中断会拖垮整个系统 |
| 在 ISR 里调 `xQueueSend()`（没 FromISR） | 未定义行为 / 断言失败 |
| 忘写 `portYIELD_FROM_ISR(woken)` | 高优先级任务要等下一个 tick 才被切换，实时性变差 |
| 每次 ISR 都 `woken = pdTRUE` | 会导致无意义的频繁切换；让内核来填这个值 |
| NVIC 优先级设成 0~4 还调 FromISR | 破坏内核临界区，随机 HardFault |
| 临界区里放 `vTaskDelay` | 系统直接卡死 |
| ISR 里做浮点 / 滤波 | 时间长，还涉及 FPU 上下文；搬到任务里 |

---

## 7. 练习

1. 把 `ISR_NOTIFY_EVERY` 改成 10，观察 HANDLER 打印频率的变化。
2. 把 `HANDLER_TASK_PRIORITY` 改成 1（比 REPORT 还低），看看唤醒是否还及时。
3. 在 ISR 里加一行 `BSP_LOG("ISR", "tick")`（故意犯错），观察输出变慢/乱序，然后删掉。
4. 把串口接收 BSP（`code/common/bsp_uart.h`）的示例回调改写成「收到一个字节就 `xQueueSendFromISR`」，和第 07 章对照。
5. 思考：为什么中断钩子要「返回 woken」而不是在钩子内部直接 `portYIELD_FROM_ISR()`？（提示：同一份 app 代码要跑在两种平台上）

---

**小结**：中断越短越好，`FromISR` + `woken` 是固定套路。记住「中断只通知、任务才干活」，你的系统就不会在高频采样下崩掉。

[上一章：精确周期](05_periodic_timing.md) · [下一章：队列](07_queue.md)
