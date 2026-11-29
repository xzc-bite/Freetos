# 第 10 章 · 事件组：一次等好几个条件

> 一句话：事件组是一排小灯，可以同时等「所有灯都亮」或「任意一盏亮」。

## 本章你将学到

- 事件位 (Event Bit) 是什么，为什么比一堆全局变量好用；
- `xEventGroupWaitBits()` 的「与 / 或」两种等待；
- 退出时自动清零的坑（尤其是多任务同时等）；
- `xEventGroupSync()` 做集合点（ rendezvous ）；
- 事件组和任务通知 eSetBits 的取舍。

---

## 1. 从「一堆标志位」说起

开机自检常见需求：传感器 OK、电机 OK、通信 OK，**三个都好了**才允许小车动起来。

裸机写法是三个 `volatile uint8_t` 标志 + 一个任务反复轮询，既费 CPU 又容易有竞态。事件组把这件事变成一次阻塞等待：

```c
#define BIT_SENSOR_READY   ( 1UL << 0 )
#define BIT_MOTOR_READY    ( 1UL << 1 )
#define BIT_COMM_READY     ( 1UL << 2 )
#define ALL_READY          ( BIT_SENSOR_READY | BIT_MOTOR_READY | BIT_COMM_READY )

bits = xEventGroupWaitBits( g_events, ALL_READY,
                            pdTRUE,   /* 返回前清掉这些位 */
                            pdTRUE,   /* 等齐所有位（AND） */
                            pdMS_TO_TICKS( 5000 ) );
```

`configUSE_EVENT_GROUPS = 1` 才可用。`EventBits_t` 在 32 位内核上有 24 个可用位（本教程用 bit0~bit4 完全够）。

---

## 2. `xEventGroupWaitBits` 五个参数

```c
EventBits_t xEventGroupWaitBits(
    EventGroupHandle_t xEventGroup,
    const EventBits_t  uxBitsToWaitFor,   /* 关心哪些位 */
    const BaseType_t   xClearOnExit,      /* pdTRUE = 返回时清掉这些位 */
    const BaseType_t   xWaitForAllBits,   /* pdTRUE = 与; pdFALSE = 或 */
    TickType_t         xTicksToWait );    /* 超时；portMAX_DELAY = 死等 */
```

| `xWaitForAllBits` | 语义 | 典型场景 |
| --- | --- | --- |
| `pdTRUE` | 所有指定位都置 1 才返回 | 开机自检、多传感器就绪 |
| `pdFALSE` | 任意一位置 1 就返回 | 报警监控（过温 / 低电量 / 急停，来一个就处理） |

返回值是**函数返回那一刻的事件位状态**，即使超时也会返回（可以据此判断是哪个条件没满足）。

> ⚠️ `xClearOnExit = pdTRUE` 会**清掉整组里这些位**，其它正在等同一位的任务可能就等不到了。如果多个任务要响应同一个事件，用 `pdFALSE`，或者改用任务通知分别发给每个任务。

---

## 3. 集合点：`xEventGroupSync()`

```c
xEventGroupSync( group,
                 my_bit,        /* 我到了：置上这个位 */
                 ALL_BITS,      /* 等所有人的位 */
                 portMAX_DELAY );
```

它等价于「置位 + 等待所有位」的原子组合。三个任务先后到达集合点，最后一个置位的瞬间，三个任务**同时被唤醒**，一起往下跑。特别适合「所有模块初始化完再一起开始控制循环」。

---

## 4. API 速查

| API | 作用 |
| --- | --- |
| `xEventGroupCreate()` | 创建事件组 |
| `xEventGroupSetBits( g, bits )` | 置位（任务里），会唤醒所有等待者 |
| `xEventGroupSetBitsFromISR( g, bits, &woken )` | 置位（中断里） |
| `xEventGroupClearBits( g, bits )` | 清位 |
| `xEventGroupGetBits( g )` | 读当前位 |
| `xEventGroupWaitBits(...)` | 阻塞等待 |
| `xEventGroupSync(...)` | 集合点 |
| `vEventGroupDelete( g )` | 删除 |

`configUSE_EVENT_GROUPS = 1`。注意 `xEventGroupSetBitsFromISR()` 内部是把操作挂到定时器守护任务去做的，所以不适合极高频中断。

---

## 5. 动手跑一跑：`code/10_event_groups`

```
cd pc_sim && build.bat && cd bin && 10_event_groups.exe
```

三组演示共 9 个任务：

| 演示 | 任务 | 预期 |
| --- | --- | --- |
| AND 等待 | 3 个 `INIT` 分别在 400/1000/1600ms 置位；`COORD` 等齐 3 位 | 1603ms 打印 `all modules ready -> robot can start!` |
| OR 等待 | `ALARM` 等任意报警位；`INJECT` 在 3.0s / 4.5s 各报一次 | 分别打印 `LOW_BATTERY` / `OVERHEAT` |
| 集合点 | `sync_A/B/C` 在 0.2 / 1.2 / 2.2s 到达 | 2.2s 时三个任务几乎同时打印 `ALL arrived -> go together!` |

输出节选：

```
[   402 ms][INIT  ] module ready, set bit 0x01
[  1002 ms][INIT  ] module ready, set bit 0x02
[  1603 ms][COORD ] all modules ready -> robot can start!
[  2202 ms][sync_C] ALL arrived -> go together!
[  2203 ms][sync_A] ALL arrived -> go together!
[  3004 ms][ALARM ] alarm #1: LOW_BATTERY (bits=0x10)
```

---

## 6. 常见误区

| 误区 | 正解 |
| --- | --- |
| 把 `xWaitForAllBits` 和 `xClearOnExit` 记反 | 第 3 个参数是 clear，第 4 个才是 AND/OR |
| 多任务等同一位却用了 `pdTRUE` 清零 | 第一个返回的任务把位清掉，其它任务永远等不到 |
| 以为事件组能传数据 | 它只有位，没有负载；要传数据用队列 |
| 在高频 ISR 里 `SetBitsFromISR` | 内部走守护任务队列，开销较大；高频用任务通知 `eSetBits` |
| 超时返回值不看 | 超时也会返回当前位，必须判断 `(bits & mask) == mask` |
| 事件组当作互斥用 | 它没有所有权概念，别拿它保护共享资源 |
| 事件位用超过 24 个 | 32 位内核上高 8 位被内核占用 |

---

## 7. 事件组 vs 任务通知 `eSetBits`

| | 事件组 | 任务通知 eSetBits |
| --- | --- | --- |
| 接收者 | 可以多个任务同时等 | 只能发给**一个**指定任务 |
| 唤醒 | 广播，所有匹配的任务都醒 | 只唤醒目标任务 |
| 额外 RAM | 需要创建事件组对象 | 0（每个任务自带） |
| 速度 | 一般 | 更快 |
| ISR 友好度 | 一般（走守护任务） | 很好 |

选法：**多任务都要知道 → 事件组；只通知一个人 → 任务通知**。

---

## 8. 练习

1. 把 `COORD` 的 `xWaitForAllBits` 改成 `pdFALSE`，它会什么时候返回？
2. 把 `xClearOnExit` 改成 `pdFALSE`，再让第二个任务也等 `ALL_READY_BITS`，观察两者是否都能返回。
3. 加一个「急停」位，`ALARM` 收到后清掉所有就绪位，让 `COORD` 停下来。
4. 把集合点改成 4 个任务（加 `BIT_SYNC_D`），确认第四个到之前没人往下走。
5. 思考：`xEventGroupSync()` 为什么必须是「置位 + 等待」的原子操作？如果拆成两步会有什么竞态？

---

**小结**：事件组擅长「多个条件组合」和「广播式通知」。多任务订阅用事件组，点对点用任务通知。

[上一章：互斥量](09_mutex.md) · [下一章：任务通知](11_task_notifications.md)
