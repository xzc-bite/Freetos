# 第 03 章 · 任务与调度

> 一句话：FreeRTOS 只做一件事——在每一刻挑出「最该跑的那个任务」，把 CPU 给它。

## 本章你将学到

- 任务的四种状态，以及它们之间怎么转换；
- 抢占式调度、时间片轮转、空闲任务；
- `xTaskCreate` 每个参数的真实含义；
- 挂起 / 恢复 / 查询状态 / 动态改优先级；
- 「高优先级任务不阻塞」会造成什么灾难。

---

## 1. 任务的四种状态

任何一个任务在任意时刻，只可能处于下面一种状态：

| 状态 | 含义 | 占 CPU 吗 |
| --- | --- | --- |
| **Running 运行** | 正在执行 | 是 |
| **Ready 就绪** | 万事俱备，只是有更高优先级的任务在跑 | 否（等着） |
| **Blocked 阻塞** | 在等时间 / 等队列 / 等信号量 | 否（睡着） |
| **Suspended 挂起** | 被 `vTaskSuspend()` 强制冻结 | 否（被关起来） |

状态转换图：

```
                 xEventGroupWaitBits / xQueueReceive / vTaskDelay
    Running  ──────────────────────────────────────────────────►  Blocked
       ▲                                                              │
       │ 被调度器选中                                    时间到 / 事件到达 │
       │                                                              ▼
    Ready   ◄────────────────────────────────────────────────────────┘
       ▲
       │ vTaskResume()
       │
    Suspended  ◄── vTaskSuspend() ── 任意状态
```

> **阻塞态是好状态**。一个设计良好的系统里，绝大多数任务绝大多数时间都在 Blocked，只有事件来了才短暂 Running。CPU 因此能空闲下来（甚至进低功耗）。

---

## 2. 调度规则

### 2.1 抢占（Preemption）

`configUSE_PREEMPTION = 1` 时，只要**更高优先级**的任务变成 Ready，内核立刻打断当前任务切过去，不等它主动让出。

`code/02_hello` 里 HELLO（优先级 2）先于 LED（优先级 1）打印，就是这条规则。

### 2.2 时间片轮转（Time Slicing）

`configUSE_TIME_SLICING = 1` 时，**同一优先级**且都处于 Ready 的多个任务，按每个 tick 轮流各跑一段。

`code/03_task_states` 里 `BLINK` 和 `PRINT` 故意设成相同优先级，开场各打印 5 行、中间不阻塞，日志会交错出现：

```
[     2 ms][BLINK ] slice demo, line 1
[     4 ms][BLINK ] slice demo, line 2
[     7 ms][PRINT ] slice demo, line 1
[     8 ms][BLINK ] slice demo, line 3
[     9 ms][PRINT ] slice demo, line 2
```

### 2.3 空闲任务（Idle Task）

启动调度器时内核自动创建优先级 0 的空闲任务。所有用户任务都阻塞时它才运行，负责清理被删除任务的资源。千万不要删它、也不要让它饿死。

`configIDLE_SHOULD_YIELD = 1` 表示：如果有同优先级（0）的用户任务就绪，空闲任务主动让出。

---

## 3. API 速查

| API | 作用 | 关键点 |
| --- | --- | --- |
| `xTaskCreate(fn, name, stack, param, prio, &handle)` | 动态创建任务 | 栈单位是「字」；返回 `pdPASS`/`errCOULD_NOT_ALLOCATE_REQUIRED_MEMORY` |
| `xTaskCreateStatic(...)` | 静态创建 | 自己提供 TCB 和栈，见 [13 章](13_memory_management.md) |
| `vTaskDelete(handle)` | 删除任务 | `NULL` 表示删自己 |
| `vTaskSuspend(h)` / `vTaskResume(h)` | 冻结 / 解冻 | 挂起不记录时间，恢复后不会补跑错过的周期 |
| `eTaskGetState(h)` | 查状态 | 调试用，需要 `INCLUDE_eTaskGetState = 1` |
| `uxTaskPriorityGet(h)` / `vTaskPrioritySet(h, p)` | 读 / 改优先级 | `NULL` 表示当前任务 |
| `vTaskStartScheduler()` | 启动调度器 | 正常不返回 |

`xTaskCreate` 的参数逐个说清楚：

```c
xTaskCreate( LedTask,               /* 1 任务函数：void (*)(void *) */
             "led",                 /* 2 名字：调试时显示，最长 configMAX_TASK_NAME_LEN */
             configMINIMAL_STACK_SIZE, /* 3 栈深（字） */
             NULL,                  /* 4 传给任务的参数，会原样传到 void *arg */
             tskIDLE_PRIORITY + 1, /* 5 优先级，越大越优先 */
             &g_led_task );         /* 6 回写句柄；不需要操作该任务可传 NULL */
```

---

## 4. 动手跑一跑：`code/03_task_states`

```
cd pc_sim && build.bat && cd bin && 03_task_states.exe
```

三个任务：

| 任务 | 优先级 | 行为 |
| --- | --- | --- |
| `BLINK` | 2 | 每 500ms 翻一次 LED |
| `PRINT` | 2 | 每 700ms 连打 3 行（和 BLINK 同优先级 → 时间片） |
| `MON` | 4 | 每秒打印另外两个任务的状态；第 3 秒挂起 PRINT，第 6 秒恢复 |

关键代码：

```c
/* 把状态枚举翻成文字，方便看日志 */
BSP_LOG( "MON", "cycle %lu | blink=%s printer=%s",
         ( unsigned long ) cycle,
         prv_state_name( eTaskGetState( g_blink_task ) ),
         prv_state_name( eTaskGetState( g_printer_task ) ) );

if( cycle == 3U ) { vTaskSuspend( g_printer_task ); }
if( cycle == 6U ) { vTaskResume( g_printer_task ); }
```

预期能看到：

- `blink=Blocked`（它大部分时间在 `vTaskDelay` 里睡觉）；
- 第 3 秒后 `printer=Suspended`，PRINT 的日志完全消失；
- 第 6 秒恢复后重新出现，但**不会补上被挂起期间的 3 轮打印**。

---

## 5. 常见误区

| 误区 | 正解 |
| --- | --- |
| 「优先级数字越小越优先」 | FreeRTOS 恰恰相反：**数字越大越优先**；0 属于空闲任务 |
| 「同优先级任务会一起跑」 | 单核上永远只有一个 Running，其余是 Ready，靠时间片轮流 |
| 「挂起和阻塞差不多」 | 阻塞是**自己在等**，条件满足自动醒；挂起是**别人强行冻结**，只能靠 `vTaskResume` |
| 「高优先级任务里可以放死循环」 | 会饿死所有低优先级任务，包括负责喂狗的任务。任何任务都要有阻塞点 |
| 「优先级设得越高越好」 | 大家都设最高 = 没有优先级。按截止期排，别按心情排 |
| 任务里用局部大数组 | 占的是任务栈；栈给小了会溢出。大缓冲区建议 `static` 或动态分配 |
| 忘记保存任务句柄 | 之后想 `vTaskSuspend` / `vTaskNotify` 就没有「身份证」了 |

---

## 6. 练习

1. 把 `MONITOR_TASK_PRIORITY` 改成 1（最低），观察它还能不能每秒准时打印。解释原因。
2. 把 `BLINK_TASK_PRIORITY` 改成 4，让它和 MON 同级，日志顺序有什么变化？
3. 给 `PRINT` 加一个「忙等 100ms」的循环（不调用 `vTaskDelay`），看看 `BLINK` 还能不能按时翻转 LED。
4. 在 MON 里加一行 `vTaskPrioritySet( g_blink_task, tskIDLE_PRIORITY + 5 )`（第 5 秒），观察状态表变化。
5. 思考：`eTaskGetState()` 查自己会返回什么？为什么查「别人」时结果可能刚打印就变了？

---

**小结**：优先级决定谁先跑，**阻塞决定 CPU 有没有空闲**。写任务时先问自己一句：「这个任务在等什么？」如果答不上来，多半会写成霸占 CPU 的死循环。

[上一章：环境准备](02_setup_and_hello.md) · [下一章：延时与轮询](04_delay_and_polling.md)
