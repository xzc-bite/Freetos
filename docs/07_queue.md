# 第 07 章 · 队列：任务之间传数据

> 一句话：队列是一个线程安全的「传送带」，先进先出、按值拷贝，满了/空了都能自动等。

## 本章你将学到

- 队列解决什么问题，和全局变量有什么本质区别；
- 「按值拷贝」的含义（为什么局部变量也能发）；
- 阻塞读写、超时、`FromISR` 版本；
- 队列长度怎么定、满了怎么办；
- 队列、流缓冲区、任务通知的选用。

---

## 1. 为什么不能用全局变量

```c
/* 错误示范 */
volatile uint16_t g_adc_value;      /* 传感器任务写 */
void CtrlTask( void * arg ) {
    for(;;) { use( g_adc_value ); ... }   /* 可能读到"写了一半"的值 */
}
```

问题有三个：**数据竞争**（读到撕裂值）、**丢数据**（生产快于消费时旧值被覆盖）、**没有同步**（消费者不知道什么时候有新数据）。

队列一次解决三件事：

- 内核保证读写原子性，不用自己加锁；
- 能缓存 N 条数据，生产快一点也不会立刻丢；
- 队列空时消费者自动阻塞，有数据时自动唤醒。

---

## 2. 按值拷贝（最重要的一句话）

`xQueueSend()` 把**整个结构体的内容拷贝进队列自己的存储区**，不是保存指针。

```c
BaseType_t app_sample_isr( void )
{
    BaseType_t      woken = pdFALSE;
    sensor_sample_t sample;          /* 局部变量，函数返回就没了 */

    sample.tick  = xTaskGetTickCountFromISR();
    sample.value = read_adc();

    /* 队列把 sample 的内容整块拷走，所以局部变量完全安全 */
    if( xQueueSendFromISR( g_sensor_queue, &sample, &woken ) != pdPASS )
    {
        g_dropped++;                 /* 满了就丢弃，中断里绝不能等 */
    }
    return woken;                    /* 交给 BSP 去决定是否立刻切换任务 */
}
```

因为拷贝的是内容，所以局部变量完全没问题。反过来，如果你要传的是很大的数据（比如一帧图像、一包点云），**不要把它整个塞进队列**，改成：

```c
typedef struct { uint8_t * buf; uint16_t len; } frame_t;   /* 队列里只放指针 */
```

这时就要自己保证：指针指向的内存在接收方用完之前不能被释放/改写。

---

## 3. API 速查

| API | 场景 | 说明 |
| --- | --- | --- |
| `xQueueCreate( len, item_size )` | 初始化 | 返回句柄，`NULL` = 堆不够 |
| `xQueueSend( q, &item, timeout )` | 任务里发送 | 满时按 `timeout` 阻塞；`0` = 不等；`portMAX_DELAY` = 死等 |
| `xQueueReceive( q, &item, timeout )` | 任务里接收 | 空时阻塞，这是消费者最常用的写法 |
| `xQueueSendFromISR( q, &item, &woken )` | 中断里发送 | 不能阻塞，满了立刻返回 `errQUEUE_FULL` |
| `xQueueReceiveFromISR(...)` | 中断里接收 | 较少用 |
| `uxQueueMessagesWaiting( q )` | 查询 | 当前排队了多少条 |
| `xQueuePeek( q, &item, timeout )` | 只看不取 | 调试用 |
| `xQueueReset( q )` | 清空 | |
| `vQueueDelete( q )` | 释放 | |

还有 `xQueueSendToFront` / `xQueueSendToBack`（`xQueueSend` 等价于后者）用于插队。

---

## 4. 队列长度怎么定

经验公式：

```
队列长度 ≈ 生产者最快速率 × 消费者最坏阻塞时间 × 安全系数(1.5~2)
```

例：传感器 100Hz（10ms 一条），处理任务最坏可能被高优先级任务压住 300ms → 需要缓存约 30 条，取 32 或 40。

长度太小 → 丢数据；太大 → 浪费 RAM（每条都要占 `item_size` 字节），而且会让数据「变旧」（延迟变大）。**采样类数据宁可丢旧的，也别攒一堆过期数据**。

---

## 5. 动手跑一跑：`code/07_queue_imu`

```
cd pc_sim && build.bat && cd bin && 07_queue_imu.exe
```

- 100Hz 模拟采样中断：每 10ms 构造一条 `sensor_sample_t` 并 `xQueueSendFromISR()`；
- `PROCESS`（优先级 3）：`xQueueReceive(..., 100ms)`，每 20 条打印一次平均值、队列积压、丢弃数；
- `HOG`（优先级 4）：第 2 秒起忙等 300ms，故意让消费者抢不到 CPU。

预期输出：

```
[  1792 ms][PROCESS] 200 samples, avg=1089, pending=0, dropped=0
[  2002 ms][HOG    ] I occupy the CPU for 300 ms (higher priority than PROCESS)
[  2302 ms][HOG    ] released; dropped samples so far = 24
[  2388 ms][PROCESS] 240 samples, avg=1029, pending=0, dropped=24
```

**观察重点**：队列只有 8 格，消费者被压住 300ms（≈30 条数据）时，多出来的大约 22~24 条被丢弃。ISR 里的处理是「计数 + 不改状态」，绝不死等：

```c
if( xQueueSendFromISR( g_sensor_queue, &sample, &woken ) == pdPASS )
{
    g_produced++;
}
else
{
    g_dropped++;        /* 队列满：真实项目里点错误灯 / 上报，不要死等 */
}
```

---

## 6. 什么时候不用队列

| 需求 | 更合适的工具 |
| --- | --- |
| 只通知「有事发生」，不带数据 | 任务通知（[11 章](11_task_notifications.md)），最省 RAM |
| 中断 → 任务的一次性事件 | 二值信号量（[08 章](08_semaphore.md)） |
| 连续字节流（串口、音频） | `xStreamBufferCreate()` / `xMessageBufferCreate()` |
| 一个生产者、多个消费者都想收同一条 | 队列做不到广播；用事件组或多份队列 |
| 很大的数据块 | 队列里放指针 + 内存池 |

---

## 7. 常见误区

| 误区 | 正解 |
| --- | --- |
| 队列里放局部变量会失效 | 队列是**按值拷贝**，局部变量完全安全 |
| 队列里放指针就万事大吉 | 指针指向的内容 lifetimes 要自己管，容易踩悬空指针 |
| ISR 里用 `xQueueSend()` | 必须用 `xQueueSendFromISR()`，且不能阻塞 |
| 队列满时让 ISR 等 | 中断不能阻塞；直接丢弃或覆盖最旧数据 |
| `xQueueReceive` 超时写 0 还以为在等 | `0` = 立刻返回；要永远等写 `portMAX_DELAY` |
| 队列长度随便给个 1 | 生产/消费速率不匹配时就狂丢数据 |
| 在队列里传很大的结构体 | 每次收发都要整块 memcpy，开销大；改传指针 |
| 多个任务同时等一个队列就以为是广播 | 每条数据只会被**一个**等待任务取走 |

---

## 8. 练习

1. 把 `QUEUE_LENGTH` 从 8 改成 40，重新跑，看 `dropped` 变成多少。
2. 把 `PROCESS_TASK_PRIORITY` 提到 5（比 HOG 高），还会丢数据吗？说明优先级设计的意义。
3. 把 `PROCESS_WAIT_MS` 改成 0，观察 CPU 占用和输出变化（提示：看 [16 章](16_debug_and_stats.md)）。
4. 加第二个消费者任务，观察一条数据会不会被两个任务都收到。
5. 把 `sensor_sample_t` 里加一个 `char name[16]` 字段，在 ISR 里填充并打印，体会「按值拷贝」。
6. 进阶：用 `xQueueCreateSet()`（队列集）让一个任务同时等多个队列和信号量。

---

**小结**：队列是「带缓冲 + 自动阻塞」的数据通道。记住三件事：**按值拷贝、ISR 用 FromISR、满了要有明确的丢弃策略**。

[上一章：中断与延迟处理](06_interrupt_and_deferred.md) · [下一章：信号量](08_semaphore.md)
