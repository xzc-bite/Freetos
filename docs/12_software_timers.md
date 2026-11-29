# 第 12 章 · 软件定时器

> 一句话：软件定时器是「内核帮你排的闹钟」，但所有闹钟共用一个守护任务，回调里千万别睡觉。

## 本章你将学到

- 软件定时器 vs 硬件定时器；
- 一次性 / 自动重载定时器，创建后必须 `Start`；
- 定时器守护任务（Timer Service / Daemon Task）与命令队列；
- `xTimerReset` 做超时检测（看门狗套路）；
- 回调里能做什么、不能做什么。

---

## 1. 软件定时器是什么

| | 硬件定时器 | 软件定时器 |
| --- | --- | --- |
| 实现 | 芯片里的 TIM 外设 | 内核用 tick 计数 + 一个任务 |
| 数量 | 有限（几个） | 理论上随便建 |
| 精度 | 高（可到 us） | 一个 tick（本教程 1ms） |
| 回调运行在哪 | 中断里 | **定时器守护任务里** |
| 适合 | 精确 PWM、精确采样触发 | 超时检测、周期轮询、LED 闪烁、心跳 |

**最重要的认知**：软件定时器的回调不是中断，它跑在一个普通任务（守护任务）里。守护任务按 `configTIMER_TASK_PRIORITY` 运行，本教程里设成了 31（最高），所以能及时处理；也正因为优先级高，**回调里一旦阻塞，会把所有低优先级任务一起拖住**。

```
任务调用 xTimerStart/Reset/Stop/ChangePeriod
        │  (只是往"命令队列"里投一条命令)
        ▼
定时器命令队列 (长度 configTIMER_QUEUE_LENGTH)
        │
        ▼
Timer Service / Daemon Task  ——→ 依次执行各个到期定时器的回调函数
```

---

## 2. API 速查

| API | 作用 |
| --- | --- |
| `xTimerCreate( name, period, auto_reload, id, callback )` | 创建；创建后处于**休眠**，还没开始计时 |
| `xTimerStart( t, timeout )` | 启动 / 重启 |
| `xTimerStop( t, timeout )` | 停止 |
| `xTimerReset( t, timeout )` | 重新计时（一次性定时器超时检测的核心） |
| `xTimerChangePeriod( t, new_period, timeout )` | 改周期 |
| `xTimerIsTimerActive( t )` | 是否在计时 |
| `pvTimerGetTimerID / vTimerSetTimerID` | 给定时器挂一个自定义数据（常用来记次数） |
| `xTimerPendFunctionCall( fn, arg1, arg2, timeout )` | 把一个函数挂到守护任务里稍后执行 |
| `xTimerDelete( t, timeout )` | 删除 |

`configUSE_TIMERS = 1`、`configTIMER_TASK_PRIORITY`、`configTIMER_QUEUE_LENGTH`、`configTIMER_TASK_STACK_DEPTH` 都要配好。

```c
TimerHandle_t t = xTimerCreate( "led", pdMS_TO_TICKS( 500 ),
                                pdTRUE,     /* 自动重载 = 周期定时器 */
                                NULL, vCallback );
configASSERT( t != NULL );
xTimerStart( t, 0 );        /* ★ 别忘了这一步！ */
```

> `xTimerCreate` 只造闹钟，`xTimerStart` 才上发条。`timeout` 是「命令队列满时要等几个 tick」，任务里常给 `pdMS_TO_TICKS(10)`，ISR 里必须用 `FromISR` 版本且给 0。

---

## 3. 回调函数的三条规矩

```c
static void vCallback( TimerHandle_t t )
{
    /* ✅ 可以：置标志、发通知、给信号量、写队列、点个灯 */
    xTaskNotifyGive( g_worker );

    /* ❌ 禁止：vTaskDelay、xSemaphoreTake(..., portMAX_DELAY)、printf 一长串、
     *          任何可能阻塞或耗时很久的操作 */
}
```

理由：所有定时器共用一个守护任务，你卡住它 = 所有定时器一起不准。

真要干重活，两种做法：

1. 回调里 `xTaskNotifyGive()` / `xQueueSend()`，让普通任务去做（**推荐**）；
2. `xTimerPendFunctionCall()` 把函数挂到守护任务队列（仍在守护任务里，依旧要短）。

---

## 4. 超时检测：一次性定时器 + Reset

这是嵌入式里非常常见的套路，比「专门开一个任务轮询时间」省得多：

```c
/* 创建一次性看门狗：500ms 没人喂就报警 */
g_watchdog = xTimerCreate( "wd", pdMS_TO_TICKS( 500 ), pdFALSE, NULL, vWdCallback );
xTimerStart( g_watchdog, 0 );

/* 控制循环每跑一轮就重置一次 */
xTimerReset( g_watchdog, 0 );

/* 一旦控制循环卡住超过 500ms，回调就会响 */
```

`code/15_robot_controller` 里就是用这个办法监视决策任务的。

---

## 5. 动手跑一跑：`code/12_sw_timer`

```
cd pc_sim && build.bat && cd bin && 12_sw_timer.exe
```

三个定时器 + 一个喂狗任务：

| 定时器 | 类型 | 看点 |
| --- | --- | --- |
| `oneshot` | 一次性 1500ms | 只响一次；回调里用 `xTimerPendFunctionCall()` 挂了一个函数 |
| `periodic` | 自动重载 500ms | 第 8 次用 `xTimerChangePeriod` 改成 250ms；第 14 次 `xTimerStop` 停掉自己 |
| `watchdog` | 一次性 600ms | `FeederTask` 每 250ms `xTimerReset`，4.0~5.2s 故意不喂 → 报警 |

输出节选：

```
[  1500 ms][ONESHOT ] fired once at t=1500 ms (auto-reload = pdFALSE)
[  1500 ms][PENDED  ] deferred function ran, arg2=42
[  4004 ms][PERIOD  ] tick #8
[  4005 ms][PERIOD  ] period changed to 250 ms
[  4034 ms][FEEDER  ] going silent on purpose...
[  4373 ms][WATCHDOG] *** TIMEOUT: nobody fed me for 600 ms ***
[  5289 ms][FEEDER  ] resume feeding
[  5511 ms][PERIOD  ] stopped myself
```

---

## 6. 常见误区

| 误区 | 正解 |
| --- | --- |
| `xTimerCreate()` 之后就以为在跑 | 必须 `xTimerStart()` |
| 回调里 `vTaskDelay()` | 会卡住整个守护任务，所有定时器一起停摆 |
| 回调里长时间 `printf` | 同上；发通知给任务去做 |
| 把软件定时器当硬件定时器用 | 精度只有 1 tick，且受守护任务优先级影响 |
| `configTIMER_QUEUE_LENGTH` 给 1 | 多个任务同时操作定时器时命令会丢（返回 `pdFAIL`） |
| `pvTimerGetTimerID` 里存局部变量的地址 | 回调时早已失效；存静态/全局数据或整数 |
| ISR 里调 `xTimerReset()` | 要用 `xTimerResetFromISR()` |
| 守护任务优先级设太低 | 定时器到期被推迟；但设太高又会抢占控制任务，需要权衡 |

---

## 7. 练习

1. 把 `ONE_SHOT_MS` 改成 3000，确认它只响一次。
2. 把 `periodic` 的 `auto_reload` 改成 `pdFALSE`，观察它响几次。
3. 把 `WATCHDOG_MS` 改成 200（小于喂狗周期 250），看会发生什么——这演示了「超时时间必须大于正常心跳间隔」。
4. 在 `prv_periodic_cb` 里加一句 `vTaskDelay(pdMS_TO_TICKS(50))`（错误示范），观察其它定时器是不是全乱了，然后删掉。
5. 用 `vTimerSetTimerID()` 给定时器挂一个结构体指针（全局静态变量），在回调里读出来打印。
6. 思考：软件定时器的回调能不能拿互斥量？如果能，为什么仍然不推荐？

---

**小结**：软件定时器适合「不精确但要多」的定时需求。记住两点：**创建后要 Start**、**回调里绝不阻塞**。

[上一章：任务通知](11_task_notifications.md) · [下一章：内存管理](13_memory_management.md)
