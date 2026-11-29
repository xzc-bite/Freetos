# 第 15 章 · 综合项目：一台会避障的小车

> 一句话：把前面 13 章的知识点串成一条真实机器人软件流水线，这份骨架可以直接拿去改电赛作品。

## 本章你将学到

- 具身智能 / 机器人软件的典型分层：感知 → 融合 → 决策 → 执行；
- 怎么把「中断、队列、互斥量、事件组、任务通知、软件定时器」放进同一个项目；
- 优先级与数据流如何对应；
- 用看门狗监视控制循环；
- 怎么把这个骨架迁移到真实小车 / 机械臂。

---

## 1. 系统架构

```
  [50Hz 定时中断]  ── vTaskNotifyGiveFromISR ──►  SensorTask (prio 5)
                                                      │ xQueueSend(sensor_msg_t)
                                                      ▼
                                                  g_sensor_queue (len 8)
                                                      │
                                                      ▼
                                                  FusionTask (prio 4)
                                  滑动平均 → mutex 保护 g_state → SetBits(STATE_READY)
                                                      │
                          EventGroup (STATE_READY | COMM_READY)
                                                      │
                                                      ▼
                                                  DecisionTask (prio 3, 10Hz)
                                  读状态 → 避障规则 → xQueueSend(motor_cmd_t)
                                  └── xTimerReset(看门狗) 喂狗
                                                      │
                                                      ▼
                                                  g_cmd_queue (len 4)
                                                      │
                                                      ▼
                                                  MotorTask (prio 6, 最高)
                                                  PWM / LED 输出

  CommTask (prio 2)  上报通信就绪，中途故意断开 1.2 秒 → 触发看门狗报警
  LogTask  (prio 1)  每秒打印状态、队列积压、剩余堆
```

### 为什么这么排优先级

| 任务 | 优先级 | 理由 |
| --- | --- | --- |
| Motor | 6 | 执行器输出最不能迟到 |
| Sensor | 5 | 采样是控制的数据源，周期 20ms |
| Fusion | 4 | 计算稍慢一点可以接受 |
| Decision | 3 | 100ms 一次，最宽松的控制环节 |
| Comm | 2 | 事件驱动，人能容忍延迟 |
| Log | 1 | 纯观察用途 |

这就是 [14 章](14_priority_and_sync_design.md) 说的 RMS 思路。

---

## 2. 每个知识点落在哪

| 知识点 | 章 | 在本项目里的位置 |
| --- | --- | --- |
| 中断只发通知 | [06](06_interrupt_and_deferred.md) | `app_sensor_isr()` 里只有 `vTaskNotifyGiveFromISR` |
| 任务通知 | [11](11_task_notifications.md) | ISR → `SensorTask` |
| 队列传数据 | [07](07_queue.md) | `g_sensor_queue` / `g_cmd_queue` |
| 互斥量 | [09](09_mutex.md) | `g_state_mutex` 保护 `g_state` |
| 事件组 | [10](10_event_groups.md) | `STATE_READY` + `COMM_READY` 两个条件 |
| 软件定时器 | [12](12_software_timers.md) | 一次性看门狗 + `xTimerReset` |
| 精确周期 | [05](05_periodic_timing.md) | DecisionTask 的控制节拍（可改用 `vTaskDelayUntil`） |
| 内存/统计 | [13](13_memory_management.md) [16](16_debug_and_stats.md) | `LogTask` 打印队列积压与剩余堆 |

---

## 3. 关键代码

### 3.1 中断：短到只有一句通知

```c
BaseType_t app_sensor_isr( void )
{
    BaseType_t woken = pdFALSE;

    g_sample_no++;
    vTaskNotifyGiveFromISR( g_sensor_task, &woken );  /* 不读传感器、不打印、不计算 */
    return woken;
}
```

### 3.2 感知：等通知、采样、入队

```c
( void ) ulTaskNotifyTake( pdTRUE, portMAX_DELAY );  /* 没通知就一直睡 */

msg.tick        = xTaskGetTickCount();
msg.distance_mm = ( uint16_t )( 100U + ( ( n * 37U ) % 800U ) );  /* 模拟测距 */
( void ) xQueueSend( g_sensor_queue, &msg, 0U );   /* 满了就丢，绝不阻塞传感器 */
```

### 3.3 融合：共享状态必须上锁

```c
if( xSemaphoreTake( g_state_mutex, pdMS_TO_TICKS( 10U ) ) == pdTRUE )
{
    g_state.distance_mm = avg;
    ( void ) xSemaphoreGive( g_state_mutex );
}
( void ) xEventGroupSetBits( g_events, BIT_STATE_READY );
```

### 3.4 决策：多条件 + 喂狗

```c
bits = xEventGroupWaitBits( g_events, READY_BITS, pdFALSE, pdTRUE, 0U );
if( ( bits & READY_BITS ) == READY_BITS )
{
    ...
    ( void ) xQueueSend( g_cmd_queue, &cmd, 0U );
    ( void ) xTimerReset( g_watchdog_timer, 0U );   /* 控制循环还活着 */
}
vTaskDelay( pdMS_TO_TICKS( CONTROL_PERIOD_MS ) );
```

注意这里 `xWaitForAllBits=pdTRUE`、`xClearOnExit=pdFALSE`：就绪位是**持续状态**，不能被一次等待清掉。

### 3.5 创建顺序（通用套路）

`app_start()` 里严格按 `先造通信对象 → 再建任务 → 最后开中断`：

```c
g_sensor_queue = xQueueCreate( ... );
g_cmd_queue    = xQueueCreate( ... );
g_state_mutex  = xSemaphoreCreateMutex();
g_events       = xEventGroupCreate();
g_watchdog_timer = xTimerCreate( ... );
/* ... xTaskCreate x 6 ... */
bsp_irq_timer_start( 50, app_sensor_isr );   /* 中断最后才打开 */
```

反过来的话，中断可能在队列还没建好时就闯进来，直接访问空句柄。

---

## 4. 动手跑一跑：`code/15_robot_controller`

```
cd pc_sim && build.bat && cd bin && 15_robot_controller.exe
```

预期能看到：

```
[     2 ms][APP     ] robot pipeline ready: ISR -> sensor -> fusion -> decision -> motor
[   102 ms][DECISION] not ready yet (bits=0x01), skip this cycle
[   102 ms][COMM    ] uplink established (COMM_READY set)
[   702 ms][DECISION] #10 dist=... -> cmd=(60,60)
[  5085 ms][COMM    ] uplink LOST (bit cleared) -> decision will stall
[  5589 ms][WATCHDOG] *** control loop stalled for 500 ms! ***
[  6280 ms][COMM    ] uplink RESTORED
[  8045 ms][LOG     ] dist=481 mm mode=0 | sensorQ=0 cmdQ=0 | heap=4179944 B
```

**观察重点**：通信断开 → 就绪位被清 → 决策任务停止喂狗 → 看门狗报警 → 恢复后自动回到正常。这就是真实机器人里「控制循环健康监测」的最小实现。

---

## 5. 迁移到真实硬件

| 模拟器里的东西 | 真实小车上换成 |
| --- | --- |
| `bsp_irq_timer_start(50, ...)` | IMU 的 DRDY 外部中断 / 定时器中断 |
| `msg.distance_mm = ...` | `HAL_UART_Receive` / I2C 读超声波或 ToF 传感器 |
| `bsp_led_on/off()` | `__HAL_TIM_SET_COMPARE()` 改 PWM 占空比、方向 GPIO |
| `CommTask` 的模拟断链 | 蓝牙 / 串口 / CAN 的实际接收任务 |
| `LogTask` | OLED 显示 / SD 卡日志 / 上位机遥测 |
| 一次性看门狗 | 独立看门狗 IWDG + 各任务「签到」事件位 |

迁移时**不要改**的：任务划分、优先级、队列、互斥量、事件组、通知——这些正是本教程要你掌握的东西。

> 想加功能？推荐顺序：① 把 `DecisionTask` 的 `vTaskDelay` 换成 `vTaskDelayUntil`（[05 章](05_periodic_timing.md)）；② 加一个 PID 结构体并放进 `g_state`；③ 用 `vTaskList()` 打印各任务栈水位（[16 章](16_debug_and_stats.md)）；④ 给每个任务加「签到位」，让看门狗能定位到底是谁卡了。

---

## 6. 常见误区

| 误区 | 正解 |
| --- | --- |
| 把所有逻辑塞进一个「主任务」 | 那就退化成裸机大循环了，失去 RTOS 的意义 |
| 中断里直接算滤波 / 打日志 | 中断只做通知，见 [06 章](06_interrupt_and_deferred.md) |
| 共享状态不加锁 | Fusion / Decision / Log 三个任务都在访问 `g_state` |
| 就绪位等待时用 `pdTRUE` 清零 | 状态型位应保持，见 3.4 节 |
| 队列满了让生产者死等 | 采样任务被拖住 → 后面的控制全部延迟；直接丢旧帧 |
| 看门狗超时时间小于正常心跳间隔 | 会不停误报；`WATCHDOG_MS` 必须明显大于 `CONTROL_PERIOD_MS` |
| 优先级按模块「重要性」排 | 按截止期排，执行器 > 采样 > 计算 > 日志 |

---

## 7. 练习

1. 把 `OBSTACLE_MM` 改成 600，观察停车次数明显增多。
2. 把 `CONTROL_PERIOD_MS` 改成 20，观察 `g_cmd_queue` 是否开始积压（看 LOG 行）。
3. 把 `MotorTask` 优先级降到 1，看执行是否还及时；再改回来。
4. 把 `DecisionTask` 的 `vTaskDelay` 换成 `vTaskDelayUntil`，对比时间戳的规整程度。
5. 给每个任务加一个「签到事件位」，看门狗超时时打印出是哪个任务没签到。
6. 加一个 `Stream Buffer` 通道，把 LogTask 的日志改成异步发送（提示：`xStreamBufferCreate`）。
7. 思考：如果传感器变成 1kHz，你会改哪些参数？（队列长度、优先级、融合窗口、日志频率）

---

**小结**：一个能用的机器人软件 = 短中断 + 分层任务 + 队列传数据 + 互斥量护状态 + 事件组管条件 + 看门狗兜底。把它吃透，电赛里的多任务框架基本就是这套。

[上一章：优先级与同步设计](14_priority_and_sync_design.md) · [下一章：调试与性能统计](16_debug_and_stats.md)
