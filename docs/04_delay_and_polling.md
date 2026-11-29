# 第 04 章 · 延时与轮询：阻塞 vs 忙等

> 一句话：`vTaskDelay()` 是「睡一会儿，把床让给别人」，`while(...);` 是「站着发呆，还占着床」。

## 本章你将学到

- 为什么 RTOS 里「等时间」必须用阻塞式 API；
- `vTaskDelay()`、`taskYIELD()`、`pdMS_TO_TICKS()` 的用法；
- 按键 20ms 轮询 + 消抖的标准写法；
- 忙等如何饿死低优先级任务；
- 什么时候该改用中断 / 信号量（引出第 08 章）。

---

## 1. 两种「等」，差别巨大

```c
/* 写法 A：阻塞（正确） */
vTaskDelay( pdMS_TO_TICKS( 20 ) );

/* 写法 B：忙等（错误） */
TickType_t t0 = xTaskGetTickCount();
while( ( xTaskGetTickCount() - t0 ) < pdMS_TO_TICKS( 20 ) ) { }
```

| | 阻塞 `vTaskDelay` | 忙等 `while` |
| --- | --- | --- |
| 任务状态 | Blocked | Running / Ready |
| 占 CPU | 不占 | 一直占满 |
| 低优先级任务 | 能正常运行 | 被饿死 |
| 功耗 | 低（可配合 tickless） | 高 |
| 精度 | 分辨率 = 1 tick | 分辨率 = 1 tick，但会挤占别人 |

`vTaskDelay(n)` 的语义是「**从现在起**至少睡 n 个 tick」。注意「从现在起」这四个字——它把本次干活花掉的时间也算进了周期，这正是 [05 章](05_periodic_timing.md) 要解决的问题。

`vTaskDelay(0)` 等价于 `taskYIELD()`：我不睡，但请让同优先级的其它任务先跑。

> `pdMS_TO_TICKS(ms)` 一定要用！本教程 1 tick = 1 ms，直接写数字似乎也能跑；但只要把 `configTICK_RATE_HZ` 从 1000 改成 100，裸写的数字就全错了。

---

## 2. 按键轮询与消抖

机械按键按下时电平会抖动几毫秒，一次按下可能被读成好几次。BSP 的 `bsp_key_is_pressed()` 只返回**原始电平**，不做消抖——这是刻意的设计：消抖属于应用逻辑。

标准做法是「20ms 周期采样 + 连续 N 次确认 + 边沿检测」：

```c
#define KEY_DEBOUNCE_SAMPLES   3U   /* 连续 3 次按下(≈60ms)才算数 */

for( ;; )
{
    if( bsp_key_is_pressed() != 0 )
    {
        pressed_samples++;
    }
    else
    {
        pressed_samples = 0U;       /* 松开就清零 */
    }

    /* 只在「从未按下 → 稳定按下」时报一次，避免按住时连发 */
    if( ( pressed_samples >= KEY_DEBOUNCE_SAMPLES ) && ( last_reported == 0 ) )
    {
        last_reported = 1;
        bsp_led_toggle();
        BSP_LOG( "POLL", "KEY PRESSED" );
    }
    else if( ( pressed_samples == 0U ) && ( last_reported != 0 ) )
    {
        last_reported = 0;          /* 等下一次按下 */
    }

    vTaskDelay( pdMS_TO_TICKS( 20 ) );
}
```

**轮询的代价**：即使没人按键，也要每 20ms 醒一次。更好的做法是让按键走外部中断（EXTI），中断里给一个信号量，任务平时一直睡着——见 [08 章](08_semaphore.md)。这就是 RTOS 相对裸机的典型收益。

---

## 3. 动手跑一跑：`code/04_key_polling`

```
cd pc_sim && build.bat && cd bin && 04_key_polling.exe
```

三个任务：

| 任务 | 优先级 | 作用 |
| --- | --- | --- |
| `POLL` | 3 | 每 20ms 采样按键、消抖、翻 LED |
| `BUSY` | 3 | 每 1.5 秒忙等 250ms（反面教材） |
| `BEAT` | 1 | 每 200ms 打印一次心跳 |

`app_sim.c` 用剧本安排了 4 次模拟按键：

```c
sim_key_press_at( 1000U, 120U );   /* 第 1000ms 按下，120ms 后松开 */
sim_key_press_at( 2600U, 120U );
...
```

预期输出（节选）：

```
[  1043 ms][POLL  ] KEY PRESSED #1 -> LED toggled
[  1403 ms][BEAT  ] alive #8 (lowest priority)
[  1502 ms][BUSY  ] round 1: busy-wait START (no blocking!)
[  1752 ms][BUSY  ] round 1: busy-wait END
[  1752 ms][BEAT  ] alive #9 (lowest priority)     ← 本该 1603ms 出现，被推迟了
```

**观察重点**：BUSY 忙等的 250ms 里，优先级最低的 BEAT 一次都没打印；而同为优先级 3 的 POLL 靠时间片还能运行。这说明「饿死的是比自己优先级低的任务」。

---

## 4. API 速查

| API | 作用 | 备注 |
| --- | --- | --- |
| `vTaskDelay( ticks )` | 相对延时，从调用时刻起睡 | 周期会漂移 |
| `vTaskDelayUntil( &last, ticks )` | 绝对周期，见 05 章 | 控制任务首选 |
| `taskYIELD()` | 主动让出 CPU 给同优先级任务 | 等价于 `vTaskDelay(0)` |
| `xTaskGetTickCount()` | 读当前 tick | ISR 里要用 `xTaskGetTickCountFromISR()` |
| `pdMS_TO_TICKS( ms )` | 毫秒 → tick | 永远用它，别手写数字 |
| `xTaskDelayUntil()` | V11 的新名字 | 本教程兼容旧写法 `vTaskDelayUntil()` |

---

## 5. 常见误区

| 误区 | 正解 |
| --- | --- |
| 用 `for(i=0;i<100000;i++);` 做延时 | 编译优化可能整段删掉；且占满 CPU、不精确 |
| `vTaskDelay(1000)` 以为是 1000 毫秒 | 参数是 **tick**，要写 `pdMS_TO_TICKS(1000)` |
| 轮询周期越短越好 | 1ms 轮询把 CPU 全花在「看一眼没按」上，用中断更划算 |
| 消抖只在按下时做 | 松开也要清零计数，否则下一次按下的边沿检测会失效 |
| 在 ISR 里 `vTaskDelay()` | 绝对禁止；中断里连 `printf` 都不该有 |
| 认为 `vTaskDelay(20)` 一定精确 20ms | 是「至少 20ms」，唤醒时可能有更高优先级任务在跑 |
| 忙等时间短就无所谓 | 只要不阻塞，低优先级任务就一直拿不到 CPU |

---

## 6. 练习

1. 把 `POLL_TASK_PERIOD_MS` 从 20 改成 100，看看 120ms 的按键还能不能被可靠识别。解释原因。
2. 把 `KEY_DEBOUNCE_SAMPLES` 改成 1，会造成什么问题？改成 10 呢？
3. 把 `BUSY_TASK_HOLD_MS` 改成 0，再观察 BEAT 的时间戳是否变规整。
4. 把 BEAT 的优先级改成 4（比 BUSY 高），忙等还能饿死它吗？这给你什么设计启发？
5. 进阶：把按键改成「外部中断 + 二值信号量」，让 POLL 任务平时完全阻塞（提示：先看 [08 章](08_semaphore.md) 的 ISR 写法）。

---

**小结**：RTOS 的效率来自「没活干的任务主动睡」。写任何循环前，先确认它有一个明确的阻塞点。

[上一章：任务与调度](03_tasks_and_scheduler.md) · [下一章：精确周期](05_periodic_timing.md)
