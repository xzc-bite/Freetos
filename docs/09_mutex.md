# 第 09 章 · 互斥量与优先级反转

> 一句话：保护共享资源要用互斥量，因为它带「优先级继承」，能把高优先级任务从尴尬的等待里救出来。

## 本章你将学到

- 什么是优先级反转，为什么它很危险；
- 优先级继承怎么解决问题；
- 互斥量 vs 二值信号量的分工；
- 递归互斥量、死锁与加锁顺序；
- `code/common/bsp_debug.c` 里为什么给串口加互斥量。

---

## 1. 先看一个事故现场

```
t=100ms  低优先级任务 L 拿到共享资源（比如 I2C 总线），开始慢慢用
t=200ms  高优先级任务 H 就绪，也要用这个资源 → 只能阻塞等待
t=250ms  中优先级任务 M 就绪，它不需要这个资源，但优先级比 L 高
         → M 抢走 CPU，L 被晾在一边，手里的资源一直没释放
         → H 被迫陪着等 M 跑完
```

**高优先级任务 H 被一个跟它毫无关系的中优先级任务 M 卡住了**，这叫**优先级反转 (Priority Inversion)**。经典案例是 1997 年火星探路者号着陆器反复重启，根因就是它。

最麻烦的是：如果有多个中优先级任务陆续就绪，反转时间**没有上限**，控制任务可能错过硬截止期。

---

## 2. 优先级继承

互斥量 (Mutex) 内置一个机制：

> 当高优先级任务 H 因为等某把互斥量而阻塞时，内核把**当前持有者 L 的优先级临时提升到 H 的优先级**；L 释放锁后立刻恢复原优先级。

于是 M（中优先级）抢不到 CPU，L 能尽快把活干完，H 很快拿到锁。反转时间被限制在「L 临界区的长度」内，是**有界**的。

二值信号量没有这个机制（因为它没有「所有者」的概念，谁都能 give），所以拿它当锁用就会出问题。

---

## 3. 互斥量 vs 二值信号量

| | 互斥量 | 二值信号量 |
| --- | --- | --- |
| 用途 | **保护共享资源**（上锁） | **事件通知**（同步） |
| 所有权 | 有，谁 take 谁必须 give | 没有，A take、B give 也可以 |
| 优先级继承 | ✅ 有 | ❌ 没有 |
| 能否在 ISR 里用 | ❌ 不能 | ✅ `xSemaphoreGiveFromISR()` |
| 递归 | 有专用递归版本 | 无 |
| 创建 | `xSemaphoreCreateMutex()` | `xSemaphoreCreateBinary()` |

一句话：**「保护东西」用互斥量，「通知事情」用信号量**，别混。

> `code/common/bsp_debug.c` 里给日志串口加了一把互斥量，就是因为多个任务同时 `BSP_LOG()` 时，谁先拿到锁谁打完一整行，否则两行日志会互相插花。PC 模拟器的 `sim_print()` 用一次 `WriteFile` 保证原子性，所以不需要锁。

---

## 4. API 速查

| API | 作用 |
| --- | --- |
| `xSemaphoreCreateMutex()` | 创建互斥量（创建后是「可用」状态） |
| `xSemaphoreTake( m, timeout )` | 上锁；拿不到就阻塞 |
| `xSemaphoreGive( m )` | 解锁；**只能由持有者调用** |
| `xSemaphoreCreateRecursiveMutex()` | 递归互斥量 |
| `xSemaphoreTakeRecursive` / `xSemaphoreGiveRecursive` | 成对使用，take 几次就要 give 几次 |
| `xSemaphoreGetMutexHolder( m )` | 查当前谁拿着锁（调试用） |
| `vSemaphoreDelete( m )` | 删除（确保没人持有） |

`configUSE_MUTEXES = 1`、`configUSE_RECURSIVE_MUTEXES = 1` 才可用。

---

## 5. 动手跑一跑：`code/09_mutex_priority_inversion`

```
cd pc_sim && build.bat && cd bin && 09_mutex_priority_inversion.exe
```

`DirectorTask` 组织两轮完全相同的实验，只换锁的类型：

| 角色 | 优先级 | 行为 |
| --- | --- | --- |
| `L` | 1 | 100ms 时拿锁，抱着锁干活 400ms |
| `H` | 5 | 200ms 时想拿同一把锁，记录等了多久 |
| `M` | 3 | 250ms 时空转 500ms，不需要锁 |

典型输出：

```
[   102 ms][L] [semaphore] got the lock, working 400 ms
[   202 ms][H] [semaphore] want the lock NOW (highest priority)
[   252 ms][M] [semaphore] busy loop START (I do not need the lock)
[   752 ms][M] [semaphore] busy loop END
[   753 ms][H] [semaphore] GOT the lock after 551 ms   ← 被 M 拖了 500ms

[  2102 ms][L] [mutex] got the lock, working 400 ms
[  2202 ms][H] [mutex] want the lock NOW (highest priority)
[  2502 ms][H] [mutex] GOT the lock after 300 ms        ← 只等 L 干完
[  2503 ms][M] [mutex] busy loop START                  ← M 被挡到后面去了
```

实验开头还演示了**递归互斥量**：`prv_nested()` 递归 3 层，每层 take/give 一次；普通互斥量这样写会把自己锁死。

---

## 6. 死锁：怎么避免

最常见的死锁是「两个任务各拿一把锁，又去要对方的锁」：

```
TaskA: take(m1) → 想拿 m2
TaskB: take(m2) → 想拿 m1     ← 互相等，永远卡住
```

四条实用规则：

1. **统一加锁顺序**：全工程规定「先 m1 后 m2」，任何地方都不许反过来；
2. **锁的粒度尽量小**：只包住真正访问共享数据的几行，别把整个函数锁起来；
3. **给 `take` 设超时**：`pdMS_TO_TICKS(50)`，超时就报错退出，别死等；
4. **临界区里不做耗时操作**：不 `vTaskDelay`、不等队列、不打印长日志。

---

## 7. 常见误区

| 误区 | 正解 |
| --- | --- |
| 拿二值信号量当锁 | 无优先级继承，可能长时间反转 |
| 在 ISR 里 take 互斥量 | 绝对禁止；ISR 里也不该 give 互斥量 |
| A 拿锁、B 解锁 | 互斥量有所有权，必须由持有者 give |
| 忘了 give | 其它任务全部卡死；建议 `if (take 成功) { ...; give; }` 成对写 |
| 锁里放 `vTaskDelay` | 白白把资源占着，还放大反转 |
| 递归调用里用普通互斥量 | 自己锁死自己；用递归版本或改设计 |
| 以为优先级继承能消灭优先级反转 | 只能**限制上界**，不能消灭；临界区还是要短 |

---

## 8. 练习

1. 把 `MID_BUSY_MS` 改成 2000，观察两轮 H 的等待时间差距放大到多少。
2. 把两轮的锁都用互斥量，确认输出接近（说明差异确实来自锁类型）。
3. 故意在 `prv_low_task()` 里漏掉 `xSemaphoreGive()`，观察系统会卡在哪里。
4. 给 `prv_low_task()` 的临界区加一行 `vTaskDelay(100)`，想想会发生什么（注意：这是错误示范）。
5. 给 `code/common/bsp_debug.c` 的日志互斥量加一个 50ms 超时，超过就丢日志并计数。
6. 思考：如果两个任务都要同时访问 I2C 和 SPI，你会怎么规定加锁顺序？

---

**小结**：互斥量 = 带所有权、带优先级继承的锁。**保护资源用互斥量，通知事件用信号量**，这一条能避开一大半同步 bug。

[上一章：信号量](08_semaphore.md) · [下一章：事件组](10_event_groups.md)
