# 附录 · 术语表、API 速查与参考资料

## A. 术语表（按字母 / 主题）

| 术语 | 含义 |
| --- | --- |
| **API** | Application Programming Interface，内核提供的函数 |
| **Blocked / 阻塞态** | 任务在等时间或等事件，不占 CPU |
| **Context Switch / 上下文切换** | 保存当前任务寄存器、恢复另一个任务的过程 |
| **Daemon Task / 守护任务** | 运行所有软件定时器回调的那个任务（Timer Service Task） |
| **Event Group / 事件组** | 一组位，支持「与 / 或」等待和多任务广播 |
| **FromISR** | 中断里专用的 API 后缀，不能阻塞 |
| **Heap / 内核堆** | FreeRTOS 自己管理的静态数组，`heap_4.c` 等实现分配算法 |
| **Idle Task / 空闲任务** | 优先级 0，系统空闲时运行，回收被删任务的资源 |
| **ISR** | Interrupt Service Routine，中断服务函数 |
| **Mutex / 互斥量** | 带所有权和优先级继承的锁 |
| **Preemption / 抢占** | 高优先级任务就绪时立即打断当前任务 |
| **Priority Inheritance / 优先级继承** | 持锁者临时提升到等待者优先级，缓解优先级反转 |
| **Priority Inversion / 优先级反转** | 高优先级任务被中优先级任务间接拖延 |
| **Queue / 队列** | 线程安全、FIFO、按值拷贝的数据通道 |
| **RMS** | Rate Monotonic Scheduling，周期越短优先级越高 |
| **Semaphore / 信号量** | 只传事件不传数据；分二值和计数 |
| **Stack High Water Mark** | 任务历史上剩余栈的最小值，用来定栈大小 |
| **TCB** | Task Control Block，任务控制块 |
| **Tick** | 内核心跳，本教程 1 tick = 1 ms |
| **Time Slicing / 时间片** | 同优先级就绪任务按 tick 轮流运行 |
| **Task Notification / 任务通知** | 每个任务自带的 32 位值，最轻量的通信方式 |
| **WCET** | Worst-Case Execution Time，最坏执行时间 |
| **xHigherPriorityTaskWoken** | FromISR API 用来告诉调用者「需要立刻切换任务」的标志 |

## B. API 速查（按功能）

### 任务

```c
xTaskCreate( fn, name, stack, param, prio, &handle )
xTaskCreateStatic( fn, name, stack, param, prio, stackbuf, &tcb )
vTaskDelete( h )            /* NULL = 删自己 */
vTaskSuspend( h ) / vTaskResume( h )
vTaskPrioritySet( h, p ) / uxTaskPriorityGet( h )
vTaskDelay( ticks ) / vTaskDelayUntil( &last, ticks )
xTaskGetTickCount() / xTaskGetTickCountFromISR()
eTaskGetState( h ) / pcTaskGetName( h )
vTaskStartScheduler()
```

### 队列与流

```c
xQueueCreate( len, item_size )
xQueueSend( q, &item, timeout )      /* = SendToBack */
xQueueReceive( q, &item, timeout )
xQueueSendFromISR( q, &item, &woken )
uxQueueMessagesWaiting( q ) / xQueuePeek / xQueueReset / vQueueDelete
xStreamBufferCreate( size, trigger ) / xMessageBufferCreate( size )
```

### 信号量与互斥量

```c
xSemaphoreCreateBinary() / xSemaphoreCreateCounting( max, init )
xSemaphoreCreateMutex() / xSemaphoreCreateRecursiveMutex()
xSemaphoreTake( s, timeout ) / xSemaphoreGive( s )
xSemaphoreGiveFromISR( s, &woken )
xSemaphoreTakeRecursive / xSemaphoreGiveRecursive
uxSemaphoreGetCount( s ) / vSemaphoreDelete( s )
```

### 事件组

```c
xEventGroupCreate()
xEventGroupSetBits( g, bits ) / xEventGroupClearBits( g, bits )
xEventGroupSetBitsFromISR( g, bits, &woken )
xEventGroupWaitBits( g, bits, clearOnExit, waitAllBits, timeout )
xEventGroupSync( g, myBit, allBits, timeout )
xEventGroupGetBits( g )
```

### 任务通知

```c
xTaskNotify( h, value, eAction ) / xTaskNotifyFromISR( h, value, eAction, &woken )
xTaskNotifyGive( h ) / vTaskNotifyGiveFromISR( h, &woken )
xTaskNotifyWait( clearOnEntry, clearOnExit, &value, timeout )
ulTaskNotifyTake( clearOnExit, timeout )
/* eAction: eNoAction / eSetBits / eIncrement /
            eSetValueWithOverwrite / eSetValueWithoutOverwrite */
```

### 软件定时器

```c
xTimerCreate( name, period, autoReload, id, callback )
xTimerStart / xTimerStop / xTimerReset / xTimerChangePeriod / xTimerDelete
pvTimerGetTimerID / vTimerSetTimerID
xTimerPendFunctionCall( fn, arg1, arg2, timeout )
```

### 内存与调试

```c
pvPortMalloc( n ) / vPortFree( p )
xPortGetFreeHeapSize() / xPortGetMinimumEverFreeHeapSize()
uxTaskGetStackHighWaterMark( h )
vTaskList( buf ) / vTaskGetRunTimeStats( buf )
taskENTER_CRITICAL() / taskEXIT_CRITICAL()
vTaskSuspendAll() / xTaskResumeAll()
configASSERT( expr )
```

### 常用宏 / 常量

```c
pdPASS / pdFAIL / pdTRUE / pdFALSE
portMAX_DELAY                 /* 无限等待 */
pdMS_TO_TICKS( ms )           /* 毫秒 → tick */
portTICK_PERIOD_MS            /* 1 tick 等于多少毫秒 */
tskIDLE_PRIORITY              /* 0 */
configMINIMAL_STACK_SIZE
errQUEUE_FULL                 /* 队列/信号量满 */
```

## C. 本仓库自定义接口

### `code/common/`（STM32 / PC 共用头文件）

```c
bsp_led_init / on / off / toggle
bsp_key_init / bsp_key_is_pressed()      /* 返回原始电平，不消抖 */
bsp_uart_init / send / set_rx_callback(cb)
bsp_irq_timer_start( freq_hz, hook ) / stop / dispatch
BSP_LOG( "TAG", "fmt", ... )            /* 带时间戳的日志，tag 最多 8 字符 */
```

### `pc_sim/sim_api.h`（只在 `app_sim.c` 里用）

```c
void app_start( void );                   /* 实验必须提供 */
void app_sim_setup( void );               /* 实验必须提供，只在 PC 上编译 */
sim_set_run_seconds( double );            /* 0 = 一直运行 */
sim_key_press_at( at_ms, hold_ms );
sim_uart_inject_at( at_ms, data, len );
sim_set_idle_hook( fn );
sim_print( fmt, ... );
sim_ms();                                /* 墙钟毫秒 */
```

> 时间单位统一：`sim_key_press_at` 的 `at_ms`、日志时间戳、`vTaskDelay` 全部用**模拟时间（tick）**，`configTICK_RATE_HZ=1000` 时 1 tick = 1 模拟毫秒。

## D. 参考资料

- FreeRTOS 官网与 API 参考：<https://www.freertos.org/>
- FreeRTOS Kernel 源码（本仓库内置 V11.3.3）：<https://github.com/FreeRTOS/FreeRTOS-Kernel>
- FreeRTOS Kernel Book（免费 PDF，Mastering the FreeRTOS Real Time Kernel）
- STM32CubeMX + FreeRTOS 官方应用笔记：ST `UM1718`、AN 系列文档
- 本仓库配置文件逐条说明：[17 章](17_freertosconfig.md)

## E. 版本与许可

- 内核：FreeRTOS Kernel **V11.3.3**（`pc_sim/FreeRTOS-Kernel/`，MIT，见该目录 `LICENSE.md`）
- 教程文字与示例代码：MIT，见仓库根目录 `LICENSE`
- 模拟器官方 Windows 移植层 `portable/MSVC-MingW/` 同样来自 FreeRTOS Kernel 项目

---

[返回章节索引](README.md) · [返回仓库首页](../README.md)
