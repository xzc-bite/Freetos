# FreeRTOS 零基础教程 · 章节索引

面向**想做具身智能 / 机器人、要参加电子设计竞赛**的大学生。从「裸机 while(1)」出发，一路讲到能自己搭一套多任务机器人控制框架。

> 每一章都是：`讲清楚概念` → `给可运行的例子` → `指出新手常踩的坑` → `留几道练习题`。
> 所有例子**不需要开发板**，在 Windows 电脑上用 `pc_sim/` 模拟器就能跑；同一份 `app_*.c` 也能直接搬进 STM32 工程。

---

## 学习路线

```
入门          01 为什么需要 RTOS        02 环境 + 第一个任务      03 任务与调度
              ↓
基本功        04 延时与轮询             05 精确周期                06 中断与延迟处理
              ↓
通信与同步    07 队列      08 信号量    09 互斥量    10 事件组    11 任务通知
              ↓
进阶          12 软件定时器            13 内存管理                14 优先级与同步设计
              ↓
实战          15 综合项目：机器人控制流水线
              ↓
工程化        16 调试与性能统计        17 FreeRTOSConfig.h 逐条   18 误区总表与自测
```

**最省时间的三条建议**

1. 先把 [02 章](02_setup_and_hello.md) 的模拟器跑起来，看到两行日志再往下学；
2. 每章都亲手改一次 `code/` 里的参数（优先级、周期、队列长度），观察日志怎么变；
3. 学完 11 章后直接做 [15 章](15_robot_project.md) 的综合项目，那是电赛/机器人项目里最常用的骨架。

---

## 章节与示例对照表

| 章 | 主题 | 对应示例目录 | 核心 API |
| --- | --- | --- | --- |
| [01](01_overview.md) | 为什么需要 RTOS、前后台系统 | — | — |
| [02](02_setup_and_hello.md) | 环境准备、第一个任务 | `code/02_hello` | `xTaskCreate` `vTaskStartScheduler` |
| [03](03_tasks_and_scheduler.md) | 任务状态、优先级、抢占、时间片 | `code/03_task_states` | `vTaskSuspend` `eTaskGetState` |
| [04](04_delay_and_polling.md) | 阻塞 vs 忙等、按键轮询消抖 | `code/04_key_polling` | `vTaskDelay` `taskYIELD` |
| [05](05_periodic_timing.md) | tick 与精确周期 | `code/05_delay_until` | `vTaskDelayUntil` `pdMS_TO_TICKS` |
| [06](06_interrupt_and_deferred.md) | ISR 只能做通知、FromISR | `code/06_isr_deferred` | `vTaskNotifyGiveFromISR` `taskENTER_CRITICAL` |
| [07](07_queue.md) | 队列传数据、拷贝语义、溢出 | `code/07_queue_imu` | `xQueueCreate` `xQueueSendFromISR` |
| [08](08_semaphore.md) | 二值 / 计数信号量 | `code/08_semaphore_key` | `xSemaphoreGiveFromISR` `xSemaphoreTake` |
| [09](09_mutex.md) | 互斥量、优先级反转 | `code/09_mutex_priority_inversion` | `xSemaphoreCreateMutex` |
| [10](10_event_groups.md) | 多事件「与 / 或」、集合点 | `code/10_event_groups` | `xEventGroupWaitBits` `xEventGroupSync` |
| [11](11_task_notifications.md) | 最轻量的任务通知 | `code/11_task_notify` | `xTaskNotify` `ulTaskNotifyTake` |
| [12](12_software_timers.md) | 软件定时器、守护任务 | `code/12_sw_timer` | `xTimerCreate` `xTimerReset` |
| [13](13_memory_management.md) | heap_1~5、动态/静态、栈水位 | `code/13_memory_heap` | `xPortGetFreeHeapSize` `xTaskCreateStatic` |
| [14](14_priority_and_sync_design.md) | 临界区、调度器锁、选型 | `code/14_critical_section` | `taskENTER_CRITICAL` `vTaskSuspendAll` |
| [15](15_robot_project.md) | 综合：避障小车流水线 | `code/15_robot_controller` | 前面全部 |
| [16](16_debug_and_stats.md) | 任务列表、CPU 占用、栈 | `code/16_runtime_stats` | `vTaskList` `vTaskGetRunTimeStats` |
| [17](17_freertosconfig.md) | 配置项逐条、CubeMX | — | `FreeRTOSConfig.h` |
| [18](18_pitfalls_and_exercises.md) | 误区总表、自测题、练习提示 | — | — |
| [附录](APPENDIX.md) | 术语表、API 速查、参考资料 | — | — |

---

## 每章的固定结构

- **本章你将学到**：先给目标，别迷路；
- **核心概念**：用生活类比讲清楚「它是什么、为什么需要」；
- **API 速查**：只列本章用得到的，参数逐个解释；
- **动手跑一跑**：对应 `code/` 目录、关键代码摘录、运行命令、预期输出；
- **常见误区**：考试/调试/比赛里最容易翻车的点；
- **练习**：改参数、加功能、思考题，附提示。

## 代码里为什么全是英文字符串？

`BSP_LOG()` 打印的内容一律用英文，注释用中文。原因是 Keil、串口助手、Windows 控制台的编码经常不一致，中文字符串容易变成乱码；而注释只给人和编译器看，不影响运行。这个约定在整套教程里都一致。

---

[返回仓库首页](../README.md)
