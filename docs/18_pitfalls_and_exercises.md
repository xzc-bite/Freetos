# 第 18 章 · 常见误区总表、自测题与练习提示

> 一句话：把全书最容易翻车的点集中成一张表，考前 / 比赛前 / 提交代码前扫一遍。

## 本章你将学到

- 按类别汇总的高频错误；
- 一套可以自测的判断题与简答题；
- 各章练习题的参考提示（不是抄答案，是给思路）；
- 一份「提交前检查清单」。

---

## 1. 误区总表

### A. 任务与调度

| ❌ | ✅ |
| --- | --- |
| 优先级数字越小越优先 | 数字越大越优先；0 属于空闲任务 |
| 任务函数 `return` | 永不返回；结束用 `vTaskDelete(NULL)` |
| 任务里没有阻塞点 | 每个任务都要有 `vTaskDelay` / 等事件 / 等队列 |
| 所有任务都设最高优先级 | 按截止期分层，见 [14 章](14_priority_and_sync_design.md) |
| 栈深当字节数 | 单位是「字」，STM32 上 1 字 = 4 字节 |
| 用 `vTaskDelay(100)` 表示 100ms | 参数是 tick，写 `pdMS_TO_TICKS(100)` |
| 用 `vTaskDelay` 做周期控制 | 会漂移；用 `vTaskDelayUntil` |

### B. 中断

| ❌ | ✅ |
| --- | --- |
| ISR 里 `printf` / `BSP_LOG` | 只清标志、取数据、发通知 |
| ISR 里调普通版 API | 一律用 `FromISR` 版本 |
| 忘了 `portYIELD_FROM_ISR(woken)` | 本教程改为「钩子 return woken」，由 BSP 统一处理 |
| NVIC 优先级数值设 0~4 还调 FromISR | 必须 ≥ `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY`（通常 5） |
| 临界区里放阻塞调用 | 临界区只放几条语句，且必须成对 |

### C. 通信与同步

| ❌ | ✅ |
| --- | --- |
| 用全局变量传数据 | 用队列（按值拷贝、自动阻塞） |
| 队列里放局部变量的地址 | 可以放**值**；放指针就要自己管生命周期 |
| 二值信号量当锁 | 保护资源用互斥量（有优先级继承） |
| 二值信号量以为能记次数 | 只有 0/1；用计数信号量或队列 |
| 多任务等同一事件位却 `xClearOnExit=pdTRUE` | 第一个返回就清掉了，其它任务等不到 |
| 事件组 / 任务通知用来传大数据 | 队列 / 流缓冲区；通知只有 32 位 |
| `timeout` 写 0 以为是「无限等」 | `0` = 不等待；无限等是 `portMAX_DELAY` |
| 靠 `vTaskDelay` 猜另一个任务做完了 | 用信号量 / 事件组 / 通知做真正的同步 |

### D. 定时器与内存

| ❌ | ✅ |
| --- | --- |
| `xTimerCreate()` 之后就等着响 | 还要 `xTimerStart()` |
| 定时器回调里 `vTaskDelay` | 会卡住整个守护任务，所有定时器停摆 |
| 静态任务的栈用局部变量 | 必须全局 / `static` |
| 开了静态分配不补回调 | 设 `configKERNEL_PROVIDED_STATIC_MEMORY = 1` 或自己实现两个函数 |
| 反复 `malloc/free` 不同大小 | heap_4 会合并，但仍要避免碎片；优先静态创建 |
| 只看当前剩余堆 | 要看 `xPortGetMinimumEverFreeHeapSize()` 的峰值 |

### E. 工程习惯

| ❌ | ✅ |
| --- | --- |
| 中文字符串打进日志 | 编码不一致会乱码；字符串用英文，注释用中文 |
| 不检查 `xTaskCreate` 返回值 | 一律 `configASSERT( ret == pdPASS )` |
| 在 `app_start()`（调度器启动前）调用阻塞 API | 只做创建和初始化 |
| 把 `app_sim.c` 加进 STM32 工程 | 它只在 PC 模拟器里编译 |
| 用断点调试时序问题 | 断点会改变时序；用带时间戳的日志 |

---

## 2. 自测题（先自己答，再看提示）

**判断题**

1. 高优先级任务一旦就绪，一定会立刻抢占正在运行的低优先级任务。
2. `vTaskDelay(0)` 与 `taskYIELD()` 效果相同。
3. 二值信号量可以在 ISR 里 `take`，只要超时给 0。
4. 队列按值拷贝，所以发送局部结构体是安全的。
5. 互斥量能在 ISR 里 give。
6. `xEventGroupWaitBits(..., pdFALSE, ...)` 表示「等所有位」。
7. 软件定时器回调运行在一个任务上下文，不是中断上下文。
8. `configTICK_RATE_HZ = 1000` 时，`pdMS_TO_TICKS(1)` 等于 1。
9. `xPortGetMinimumEverFreeHeapSize()` 只会减小，不会增大。
10. 任务通知可以广播给多个等待任务。

**简答题**

11. 为什么「中断只通知、任务做处理」？举两个具体风险。
12. 什么是优先级反转？互斥量为什么能缓解它？
13. `vTaskDelay` 和 `vTaskDelayUntil` 在干活耗时 20ms、目标周期 100ms 时，各自实际周期是多少？
14. 队列长度怎么估算？给一个公式并说明安全系数。
15. 一个任务创建后一直不打印，列出至少 4 个排查方向。

<details>
<summary>点击展开参考答案</summary>

1. ✅（`configUSE_PREEMPTION = 1` 时；除非当前处于临界区）。
2. ✅。
3. ❌。中断里不能 `take`；`take` 可能阻塞，且大多数移植层不支持。
4. ✅。
5. ❌。互斥量有所有权概念，ISR 里既不能 take 也不该 give；事件通知用信号量或任务通知。
6. ❌。第 4 个参数 `pdFALSE` 是「或」（任意一位），`pdTRUE` 才是「与」。
7. ✅。跑在 Timer Service / Daemon Task 里。
8. ✅（1 tick = 1ms）。若把 tick 改成 100Hz，`pdMS_TO_TICKS(1)` 会是 0，这就是必须用宏的原因。
9. ✅。它记录历史最低点。
10. ❌。通知是定向发给一个任务的；广播用事件组。
11. ISR 太长会丢其它中断、让所有任务停摆；ISR 没有任务上下文，任何可能阻塞的 API（打印、延时、拿锁）都会造成未定义行为或卡死。
12. 低优先级持锁者被中优先级任务抢占，导致等锁的高优先级任务被间接拖延。互斥量的优先级继承把持锁者临时提升到等待者的优先级，让中优先级任务插不进来，反转时间被限制在临界区长度内。
13. `vTaskDelay` → 120ms（20 + 100，逐轮漂移）；`vTaskDelayUntil` → 100ms。
14. `长度 ≈ 生产者最快速率 × 消费者最坏阻塞时间 × (1.5~2)`。安全系数用来覆盖调度抖动和偶发长任务。
15. ① 句柄/堆是否够（`xTaskCreate` 返回值）；② 优先级是否被一直抢占；③ 是否卡在某个永远等不到的信号量/队列/事件位；④ 栈是否溢出；⑤ 任务函数是否提前 `return`；⑥ 日志互斥量/串口是否正常；⑦ `vTaskList()` 看它到底是什么状态。

</details>

---

## 3. 各章练习提示

| 章 | 提示方向 |
| --- | --- |
| [01](01_overview.md) | 按「截止期」而不是「重要性」拆任务；想想日志放哪一层 |
| [02](02_setup_and_hello.md) | 同优先级时创建顺序决定第一次谁先跑；`configASSERT` 能在开发期立刻暴露失败 |
| [03](03_tasks_and_scheduler.md) | 低优先级观察员会被抢占；`eTaskGetState` 是采样瞬间值 |
| [04](04_delay_and_polling.md) | 轮询周期要小于按键持续时间；消抖次数 × 周期 = 确认时间 |
| [05](05_periodic_timing.md) | 用 `xTaskGetTickCount()` 打点算平均周期；超时时 `vTaskDelayUntil` 会追赶 |
| [06](06_interrupt_and_deferred.md) | `FromISR` 的 `woken` 由内核填写；BSP 统一做切换才能让 app 代码跨平台 |
| [07](07_queue.md) | 增大队列长度 / 提升消费者优先级都能减少丢失，但代价不同（RAM vs 实时性） |
| [08](08_semaphore.md) | 计数最大值、生产/消费速率决定溢出时刻；边沿检测要在 ISR 里做 |
| [09](09_mutex.md) | 拉长 M 的忙等，两轮差距会成比例放大；漏 give 会让所有等待者卡死 |
| [10](10_event_groups.md) | AND/OR 由第 4 个参数决定；清零会影响其它等待者 |
| [11](11_task_notifications.md) | 优先级决定「连发」会不会被拆开；`eSetValueWithoutOverwrite` 会返回 `pdFAIL` |
| [12](12_software_timers.md) | `WATCHDOG_MS` 必须大于正常心跳间隔；回调阻塞会拖住全部定时器 |
| [13](13_memory_management.md) | heap_1 不会释放；堆差值 = 队列结构体 + len × item_size |
| [14](14_priority_and_sync_design.md) | `volatile` 不保证原子性；`vTaskSuspendAll` 期间不要调阻塞 API |
| [15](15_robot_project.md) | 控制周期变短要看 `cmdQ` 积压；加签到事件位可定位卡住的任务 |
| [16](16_debug_and_stats.md) | `IDLE` 还在跑说明 CPU 没有被某个高优先级任务霸占 |
| [17](17_freertosconfig.md) | 改配置后务必全量重编译；`configMAX_PRIORITIES` 要大于守护任务优先级 |

---

## 4. 提交 / 演示前检查清单

```
[ ] build.bat clean && build.bat  全量编译无 warning
[ ] 每个示例都能跑到 "[SIM] ... simulation finished. Bye!"
[ ] 没有在 ISR 里出现 BSP_LOG / vTaskDelay / 非 FromISR API
[ ] 每个 xTaskCreate / xQueueCreate 都检查了返回值
[ ] 每个任务都有阻塞点
[ ] 中文只出现在注释里，字符串一律英文
[ ] STM32 工程里没有加入 app_sim.c
[ ] NVIC 优先级数值 >= 5（用到 FromISR 的中断）
[ ] configCHECK_FOR_STACK_OVERFLOW = 2（STM32）
[ ] README 里的章节 / 示例目录对照表与实际文件一致
```

---

## 5. 下一步

- 想深入内核实现：读 `pc_sim/FreeRTOS-Kernel/tasks.c` 的 `vTaskSwitchContext()`、`queue.c` 的 `xQueueGenericSend()`；
- 想看官方资料：<https://www.freertos.org/features.html>、FreeRTOS Kernel Book（免费 PDF）；
- 想练手：把 [15 章](15_robot_project.md) 的骨架搬到你的开发板上，加一个真实传感器和两个电机。

---

[上一章：FreeRTOSConfig.h](17_freertosconfig.md) · [返回章节索引](README.md) · [附录：术语与 API 速查](APPENDIX.md)
