# 第 11 章 · 任务通知：最轻、最快的通信

> 一句话：每个任务自带一个 32 位通知值，不用创建任何对象，就能完成信号量/事件标志能做的事。

## 本章你将学到

- 任务通知为什么比信号量快、比队列省内存；
- `xTaskNotify` 的四种动作：`eSetValueWithOverwrite` / `eSetBits` / `eIncrement` / `eNoAction`；
- `xTaskNotifyWait()` 与 `ulTaskNotifyTake()` 的区别；
- 一个任务从 ISR 收「命令值」，另一个把通知当计数信号量用；
- 任务通知的局限，什么时候该老老实实用队列。

---

## 1. 它是什么

FreeRTOS 给**每个任务**内置一个 32 位的通知值（V10.4 起还可以是数组，由 `configTASK_NOTIFICATION_ARRAY_ENTRIES` 决定，默认 1）。不需要 `xQueueCreate()`，不需要 `xSemaphoreCreateBinary()`，因此：

- **省 RAM**：不额外分配对象；
- **快**：官方数据表明，用任务通知替代二值信号量，唤醒速度约快 45%；
- **ISR 友好**：`xTaskNotifyFromISR()` 非常短。

代价是：通知是**定向**发给某个任务的，只有一个 32 位值，不能缓存一串消息，也不支持多个任务同时等同一个通知。

---

## 2. 四种动作

```c
/* 发给指定任务 */
xTaskNotify( task, value, eAction );

/* 中断里 */
xTaskNotifyFromISR( task, value, eAction, &woken );
```

| `eNotifyAction` | 效果 | 类比 |
| --- | --- | --- |
| `eSetValueWithOverwrite` | 直接写值，旧值被覆盖 | 邮箱里永远只有最新一封 |
| `eSetValueWithoutOverwrite` | 旧值没被读走则不写，返回 `pdFAIL` | 不覆盖未读消息 |
| `eSetBits` | 按位或 | 轻量事件组（但只给一个任务） |
| `eIncrement` | 值 +1 | 轻量计数信号量 |
| `eNoAction` | 只通知，不改值 | `xTaskNotifyGive()` 用的就是它 |

接收端两种方式：

```c
/* A. 读出一个 32 位值（配合 eSetValue* / eSetBits） */
uint32_t val;
xTaskNotifyWait( 0, 0, &val, portMAX_DELAY );

/* B. 当计数信号量用（配合 eIncrement / xTaskNotifyGive） */
uint32_t count = ulTaskNotifyTake( pdTRUE, portMAX_DELAY );
/* pdTRUE  = 取到后清零，返回清零前的值（一次收一批）
   pdFALSE = 每次只减 1，等价于计数信号量 */
```

`xTaskNotifyWait()` 前两个参数是「进入时清除的位 / 退出时清除的位」，写 0 表示不动它们。

---

## 3. 100Hz 中断发命令

```c
BaseType_t app_irq_isr( void )
{
    BaseType_t woken = pdFALSE;
    uint32_t   cmd;

    if( ( ++g_irq_count % 10U ) == 0U )          /* 每 100ms 一次 */
    {
        cmd = 0x10U + ...;                       /* 0x10 采样 / 0x20 校准 / 0x30 上报 */
        xTaskNotifyFromISR( g_worker_task, cmd,
                            eSetValueWithOverwrite, &woken );
    }
    return woken;
}
```

`eSetValueWithOverwrite` 意味着：**如果接收任务还没来得及读，新命令会把旧命令覆盖掉**。这对「上报最新状态」很合适，对「一条都不能丢的命令流」就很危险——后者要用队列（[07 章](07_queue.md)）。

---

## 4. 动手跑一跑：`code/11_task_notify`

```
cd pc_sim && build.bat && cd bin && 11_task_notify.exe
```

三个玩法：

| 角色 | 做什么 |
| --- | --- |
| 100Hz 模拟中断 | 每 10 次发一条命令值给 `WORKER` |
| `WORKER` (prio 5) | `xTaskNotifyWait()` 读出值，打印是「采样/校准/上报」 |
| `PRODUCER` (prio 4) | 每 1.5s 连发 3 次 `xTaskNotifyGive()` 给 `COUNTER` |
| `COUNTER` (prio 2) | `ulTaskNotifyTake(pdTRUE, ...)` 一次收到「3」 |

```
[  5503 ms][WORKER  ] cmd #55 = 0x20 (calibrate)
[  6016 ms][PRODUCER] round 4: sent 3 notifications (no queue created)
[  6021 ms][COUNTER ] got a burst of 3 notifications in one take
```

> **优先级小细节**：`PRODUCER` 必须比 `COUNTER` 优先级高，否则第一次 `xTaskNotifyGive()` 就会把 `COUNTER` 唤醒并抢占，三条通知会被拆成三次收到。这就是「通知可以累加」和「调度时机」的相互作用，很值得亲自改一下参数体会。

---

## 5. 和队列 / 信号量怎么选

| 需求 | 首选 |
| --- | --- |
| 中断通知某个任务「有事了」 | **任务通知**（最轻） |
| 传一串结构化数据、要缓存 | **队列** |
| 多个任务等同一个事件 | **事件组** / 信号量 |
| 保护共享资源 | **互斥量** |
| 传一个大缓冲区 | 队列里放指针 |
| 既要通知又要带一点状态 | 任务通知 `eSetBits`（32 位够用时） |

---

## 6. 常见误区

| 误区 | 正解 |
| --- | --- |
| 以为任务通知能广播 | 只发给一个指定任务；广播用事件组 |
| 用 `eSetValueWithOverwrite` 传命令流 | 会丢命令；改 `eSetValueWithoutOverwrite` 或队列 |
| 把 `ulTaskNotifyTake(pdTRUE,...)` 当成「收一个」 | `pdTRUE` 是**清零并返回总数**；要一个一个收用 `pdFALSE` |
| 忘了 `configUSE_TASK_NOTIFICATIONS = 1` | 相关 API 根本不会被编译进来 |
| ISR 里用 `xTaskNotify()` | 要用 `xTaskNotifyFromISR()` |
| 多个地方给同一任务发不同含义的值 | 没有协议很容易互相覆盖；用 `eSetBits` 分位，或直接上队列 |
| 在通知回调里做耗时工作 | 通知应该在任务里处理，别塞进 ISR |

---

## 7. 练习

1. 把 `eSetValueWithOverwrite` 改成 `eSetValueWithoutOverwrite`，观察 `WORKER` 收到的命令数变化。
2. 把 `PRODUCER_TASK_PRIORITY` 改回比 `COUNTER` 低，看看「burst of 3」会变成什么。
3. 把 `PRODUCER_BURST` 改成 7，确认 `COUNTER` 一次收到 7。
4. 用 `eSetBits` 实现「三个不同来源的事件位」，在 `WORKER` 里用 `xTaskNotifyWait(0, bits, &val, ...)` 分辨是哪一位。
5. 把 `configTASK_NOTIFICATION_ARRAY_ENTRIES` 改成 2（在 `pc_sim/FreeRTOSConfig.h`），试试 `xTaskNotifyIndexed()` 给同一个任务开两个独立通道。
6. 思考：为什么通知比二值信号量快？提示：想想少了哪次内存分配和链表查找。

---

**小结**：任务通知是「零对象、定向、32 位」的通信方式。只要是一对一、数据量小，优先用它。

[上一章：事件组](10_event_groups.md) · [下一章：软件定时器](12_software_timers.md)
