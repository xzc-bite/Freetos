# 第 05 章 · tick、时间漂移与精确周期

> 一句话：做控制循环要用 `vTaskDelayUntil()`，`vTaskDelay()` 会让你的 100Hz PID 慢慢变成 83Hz。

## 本章你将学到

- tick 是什么、`pdMS_TO_TICKS()` 为什么必须写；
- `vTaskDelay()` 与 `vTaskDelayUntil()` 的本质差别；
- 时间漂移怎么产生、为什么对控制算法有害；
- 超时（干活时间 > 周期）会发生什么；
- 怎么给控制任务挑周期。

---

## 1. tick：内核的心跳

FreeRTOS 靠一个硬件定时器周期性产生「节拍中断」，每来一次 tick：

1. `xTickCount++`；
2. 检查有没有任务的延时到期，把到期的置为 Ready；
3. 如果同优先级有其它就绪任务，做时间片轮转；
4. 必要时触发一次任务切换。

```c
#define configTICK_RATE_HZ    ( ( TickType_t ) 1000 )   /* 1 tick = 1 ms */
```

`configTICK_RATE_HZ` 越大，时间分辨率越高，但**节拍中断越频繁、切换开销越大**。1000Hz 对教学和 STM32F4 是合适的；电池供电产品常用 100~1000Hz 并配合 tickless 低功耗。

```c
vTaskDelay( pdMS_TO_TICKS( 100 ) );   /* 正确：100ms → 100 tick */
vTaskDelay( 100 );                    /* 换到 100Hz 配置下就变成 1 秒！ */
```

---

## 2. 两种延时，差一个「参照点」

```
vTaskDelay(100)         = 「从现在起睡 100」
    实际周期 = 干活时间 + 100
    干活 20ms → 周期 120ms，每轮都往后漂

vTaskDelayUntil(&t,100) = 「保证下一次醒来时刻 = 上次目标时刻 + 100」
    干活花掉的 20ms 从睡眠里扣掉
    干活 20ms → 周期仍是 100ms
```

标准写法（背下来）：

```c
void ControlTask( void * arg )
{
    TickType_t last_wake = xTaskGetTickCount();   /* ① 进循环前记一次 */

    for( ;; )
    {
        read_sensor();
        compute_pid();
        apply_pwm();

        /* ② 参数是「上次目标唤醒时刻的地址」，函数内部会自动累加一个周期 */
        vTaskDelayUntil( &last_wake, pdMS_TO_TICKS( 10 ) );
    }
}
```

`last_wake` 千万不要每轮重新赋 `xTaskGetTickCount()`，否则就退化成 `vTaskDelay()` 了。

> FreeRTOS V11 里新名字是 `xTaskDelayUntil()`（返回 `BaseType_t`），`vTaskDelayUntil()` 是兼容旧代码的宏。本教程沿用旧写法，STM32 CubeMX 生成的代码里两种都常见。

---

## 3. 动手跑一跑：`code/05_delay_until`

```
cd pc_sim && build.bat && cd bin && 05_delay_until.exe
```

两个任务做完全一样的事：目标 100ms 周期、每轮先「干活」20ms。

| 任务 | 延时方式 | 理论平均周期 |
| --- | --- | --- |
| `DRIFT` | `vTaskDelay(100)` | 120 ms |
| `EXACT` | `vTaskDelayUntil(&t, 100)` | 100 ms |

预期输出：

```
[   823 ms][EXACT ] cycle  9  t=  823 ms  delta=100 ms
[   862 ms][DRIFT ] cycle  8  t=  862 ms  delta=120 ms
...
[  1603 ms][EXACT ] SUMMARY: 16 cycles, average period=100 ms (target 100 ms)
[  1922 ms][DRIFT ] SUMMARY: 16 cycles, average period=120 ms (target 100 ms)
```

`delta` 是相邻两轮的时间差。DRIFT 稳定在 120ms，EXACT 稳定在 100ms——**差出来的 20ms 就是干活时间**。

> 在真实控制里，采样周期抖动会让 PID 的微分项忽大忽小、滤波器相位错乱，甚至让电机啸叫。所以「周期任务」一律用 `vTaskDelayUntil()`。

---

## 4. 如果干活时间比周期还长？

`vTaskDelayUntil()` 发现「目标时刻已经过去了」时，会立刻返回并连续追赶若干个周期（`xTaskDelayUntil()` 的返回值就是跳过的周期数）。这不会让后面的周期全部顺延，但意味着**这一段时间里控制循环是失控的**。

工程上的处理：

- 用 `uxTaskGetStackHighWaterMark()` 之外，还要测量最坏执行时间（WCET）；
- 周期至少留 30%~50% 余量；
- 重计算放到低优先级任务，高优先级只做采样和输出；
- 必要时降低采样率，别硬扛。

---

## 5. 常见误区

| 误区 | 正解 |
| --- | --- |
| `vTaskDelay(100)` 当成 100ms | 参数是 tick，必须 `pdMS_TO_TICKS()` |
| 用 `vTaskDelay()` 做 PID 循环 | 会漂移；周期 = 干活 + 延时 |
| 每轮重置 `last_wake` | 直接退化成相对延时，白写了 |
| `vTaskDelayUntil` 能修复超时 | 不能，只能保证「不累积漂移」；超时要改设计 |
| tick 越高越好 | 中断开销随之上升；够用即可 |
| 在 ISR 里调 `xTaskGetTickCount()` | 用 `xTaskGetTickCountFromISR()` |
| 认为时间戳 = 真实墙上时间 | PC 模拟器里是模拟时间，见 [16 章](16_debug_and_stats.md) |

---

## 6. 练习

1. 把 `WORKLOAD_MS` 改成 0，两个任务的周期分别变成多少？为什么？
2. 把 `WORKLOAD_MS` 改成 120（大于周期 100），观察 EXACT 的输出，理解「追赶」。
3. 把 `PERIOD_MS` 改成 50、`configTICK_RATE_HZ` 改成 100（在 `pc_sim/FreeRTOSConfig.h`），重新编译，看 `pdMS_TO_TICKS` 是否仍然正确。
4. 给 `ControlTask` 加一个「本轮耗时超过周期就点亮 LED 报警」的判断。
5. 思考：为什么用 `xTaskGetTickCount()` 记录的 `first/last` 能算出平均周期，而用 `sim_ms()`（墙钟）算不出来？

---

**小结**：`vTaskDelay` = 相对休息，`vTaskDelayUntil` = 绝对节拍。控制、采样、通信心跳这类「周期性任务」，默认用后者。

[上一章：延时与轮询](04_delay_and_polling.md) · [下一章：中断与延迟处理](06_interrupt_and_deferred.md)
