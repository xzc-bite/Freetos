# 第 08 章 · 信号量：只传「事件发生了」

> 一句话：信号量不传数据，只传一个「可以走了」的信号；二值的是门铃，计数的是通行证。

## 本章你将学到

- 二值信号量 vs 计数信号量，各自适合什么场景；
- 为什么「中断 → 任务」首选二值信号量；
- 二值信号量**不记次数**这个最容易踩的坑；
- `give` / `take` / `FromISR` / `uxSemaphoreGetCount`；
- 信号量和互斥量的分工（互斥量放 [09 章](09_mutex.md)）。

---

## 1. 两种信号量

| | 二值信号量 | 计数信号量 |
| --- | --- | --- |
| 计数值 | 只能是 0 或 1 | 0 ~ 最大值 N |
| 典型用途 | **事件通知**（按键来了、DMA 完成、数据到了） | **资源计数**（还剩几个缓冲区 / 车位），或累积多次事件 |
| 创建 | `xSemaphoreCreateBinary()` | `xSemaphoreCreateCounting(N, 0)` |
| 初始值 | 0（第一次 take 会阻塞） | 自己指定 |
| 连续 give 3 次 | 只记住 1 次 | 记住 3 次 |

一句话记忆：

- **二值信号量 = 门铃**：按 3 下，主人只听到「有人按过门铃」，不知道按了几下；
- **计数信号量 = 取号机**：按 3 下就出 3 个号，一个一个处理。

> ⚠️ 别用二值信号量保护共享资源！它**没有优先级继承**，会导致优先级反转。保护资源必须用互斥量。

---

## 2. 标准套路：中断给、任务拿

```c
/* 全局句柄 */
SemaphoreHandle_t g_key_semaphore;

void app_start( void )
{
    g_key_semaphore = xSemaphoreCreateBinary();
    configASSERT( g_key_semaphore != NULL );
    /* ...创建任务、打开按键中断... */
}

/* 中断：只 give，不做别的 */
BaseType_t app_key_scan_isr( void )
{
    BaseType_t woken = pdFALSE;

    if( 检测到按下的上升沿 )
    {
        xSemaphoreGiveFromISR( g_key_semaphore, &woken );
    }
    return woken;
}

/* 任务：没事件就一直睡 */
void WorkerTask( void * arg )
{
    for( ;; )
    {
        xSemaphoreTake( g_key_semaphore, portMAX_DELAY );  /* 阻塞，不占 CPU */
        handle_key();                                       /* 慢慢处理 */
    }
}
```

对比裸机的「20ms 轮询」（[04 章](04_delay_and_polling.md)）：任务平时完全不运行，按键一到立刻被唤醒，**又省 CPU 又及时**。

---

## 3. API 速查

| API | 作用 |
| --- | --- |
| `xSemaphoreCreateBinary()` | 创建二值信号量，初始计数 0 |
| `xSemaphoreCreateCounting( max, init )` | 创建计数信号量 |
| `xSemaphoreTake( sem, timeout )` | 拿一个信号；`portMAX_DELAY` 死等，`0` 不等立刻返回 |
| `xSemaphoreGive( sem )` | 发一个信号（任务里） |
| `xSemaphoreGiveFromISR( sem, &woken )` | 发一个信号（中断里） |
| `uxSemaphoreGetCount( sem )` | 查当前计数值 |
| `vSemaphoreDelete( sem )` | 删除 |

`configUSE_COUNTING_SEMAPHORES` 必须为 1 才能用计数信号量（本教程已打开）。

---

## 4. 动手跑一跑：`code/08_semaphore_key`

```
cd pc_sim && build.bat && cd bin && 08_semaphore_key.exe
```

实验分两条线：

**A. 二值信号量（按键）**

`app_sim.c` 在 1.0s、1.1s、1.2s 连按三次，`WORKER` 处理一次要 300ms。ISR 做边沿检测（只在「松开→按下」那一次 give，否则按住 60ms 会被 100Hz 扫描连发 6 次）。

```
[  1010 ms][WORKER] key event #1 (ISR sent 1), slow work starts
[  1310 ms][WORKER] key event #2 (ISR sent 2), slow work starts
...
```

对比 `WORKER` 处理的次数和 `ISR sent` 次数，就能看到**快速连按被合并成了一次**。需要记住次数就换计数信号量或队列。

**B. 计数信号量（令牌）**

`PRODUCER` 每 200ms 给一个令牌，`CONSUMER` 每 700ms 拿一个，最大 5 个：

```
[  1602 ms][PRODUCER] give #9 -> FULL (overflow!), count=5
[  2102 ms][CONSUMER] take #4, remaining=4
[  2202 ms][PRODUCER] give #12 -> ok, count=5
```

生产快于消费，计数很快顶到 5，之后 `xSemaphoreGive()` 返回 `pdFALSE`（相当于「令牌发不出去了」）。真实项目里这往往意味着**消费端该提速了**。

---

## 5. 常见误区

| 误区 | 正解 |
| --- | --- |
| 用二值信号量当互斥锁 | 没有优先级继承，会优先级反转；用互斥量 |
| 以为二值信号量能记次数 | 只有 0/1，连发多次只算一次 |
| 创建后直接 `take` 期望成功 | 二值初始为 0，第一次 take 会阻塞 |
| ISR 里用 `xSemaphoreGive()` | 必须 `xSemaphoreGiveFromISR()` |
| ISR 里 `xSemaphoreTake()` | 中断不能阻塞，绝大多数情况不允许 |
| 按键 ISR 不做边沿检测 | 按住不放会连发几十次事件 |
| `timeout` 写 `0` 还以为是「无限等」 | `0` 是**不等待**；无限等是 `portMAX_DELAY` |
| 在 `app_start()` 里 `take` | 调度器还没启动，会触发断言 |

---

## 6. 练习

1. 把 `COUNTING_SEM_MAX` 改成 3，观察 FULL 出现的时间提前多少。
2. 把 `CONSUMER_TASK_PERIOD_MS` 改成 150（消费比生产快），计数信号量还会溢出吗？
3. 把连按改成间隔 400ms 的三次（每两次都超过 `WORKER_BUSY_MS`），还会丢事件吗？
4. 把 `g_key_semaphore` 换成计数信号量（最大 5），比较「ISR sent」与「handled」的差值。
5. 思考：DMA 传输完成中断里该 give 二值信号量还是计数信号量？为什么？
6. 进阶：把 `xSemaphoreTake` 的超时改成 500ms，超时时打印一行提示，做出「等不到就走别的分支」的逻辑。

---

**小结**：二值信号量做**事件同步**（中断→任务），计数信号量做**资源/次数统计**。记住它不传数据，也不保护资源。

[上一章：队列](07_queue.md) · [下一章：互斥量](09_mutex.md)
