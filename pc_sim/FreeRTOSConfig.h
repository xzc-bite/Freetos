/*
 * FreeRTOSConfig.h —— PC 模拟器专用的 FreeRTOS 内核配置文件
 * ---------------------------------------------------------------------------
 * 这个文件只在 PC 模拟器（pc_sim/）里使用。
 * 在 STM32 上，FreeRTOSConfig.h 由 STM32CubeMX 自动生成（见 docs/17 章）。
 *
 * 两边的配置尽量保持一致，这样同一个 app_*.c 文件在 PC 和开发板上的
 * 行为才是一样的。配置项的含义在 docs/17 章有逐条讲解。
 *
 * 注意：文件里的中文只在注释中出现；字符串一律用英文，
 *       这样在 Keil、串口助手、Windows 控制台里都不会乱码。
 */

#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/*===== 内核运行时统计用的高精度计数器（由 sim_core.c 提供）==================*/
extern unsigned long long sim_hrt_ticks( void );
#define portGET_RUN_TIME_COUNTER_VALUE()    sim_hrt_ticks()
#define portCONFIGURE_TIMER_FOR_RUN_TIME_STATS()    do { } while( 0 )   /* PC 上无需配置硬件 */

/* 断言失败时的处理函数（由 sim_core.c 提供：打印位置并结束进程） */
void sim_assert_failed( const char * file, int line );

/*===========================================================================*
 *                          1. 基础配置
 *===========================================================================*/

/* 单核：PC 模拟器只模拟一个 CPU 核 */
#define configNUMBER_OF_CORES                    1

/* 1 = 抢占式调度（高优先级任务随时可以打断低优先级任务） */
#define configUSE_PREEMPTION                     1

/* 1 = 同优先级的任务按时间片轮流运行 */
#define configUSE_TIME_SLICING                   1

/* 系统节拍频率：1000Hz，即 1 个 tick = 1ms */
#define configTICK_RATE_HZ                       ( ( TickType_t ) 1000 )

/* tick 计数器的位宽：32 位 */
#define configTICK_TYPE_WIDTH_IN_BITS            TICK_TYPE_WIDTH_32_BITS

/* 可用的任务优先级个数（0 ~ 31，数字越大优先级越高，0 是空闲任务） */
#define configMAX_PRIORITIES                     ( 32 )

/* 空闲任务、软件定时器任务默认的栈大小（单位：字，PC 上 1 个字 = 8 字节） */
#define configMINIMAL_STACK_SIZE                 ( ( configSTACK_DEPTH_TYPE ) 256 )

/* 任务名字的最大长度（含结尾的 '\0'） */
#define configMAX_TASK_NAME_LEN                  ( 24 )

/* 内核不会在 PC 上直接使用这个时钟频率，这里只是占位 */
#define configCPU_CLOCK_HZ                       ( 1000000000UL )

/* 空闲任务中，如果有同优先级任务就绪，是否主动让出 CPU */
#define configIDLE_SHOULD_YIELD                  1

/*===== 内核对象开关 =========================================================*/

#define configUSE_MUTEXES                        1   /* 是否启用互斥量 */
#define configUSE_RECURSIVE_MUTEXES              1   /* 是否启用递归互斥量 */
#define configUSE_COUNTING_SEMAPHORES            1   /* 是否启用计数信号量 */
#define configUSE_QUEUE_SETS                     1   /* 是否启用队列集 */
#define configQUEUE_REGISTRY_SIZE                0   /* 队列登记表大小（调试用，0 = 不用） */

/* 任务通知：FreeRTOS 里最轻量、最快的任务间通信方式 */
#define configUSE_TASK_NOTIFICATIONS             1
#define configTASK_NOTIFICATION_ARRAY_ENTRIES    1   /* 每个任务有几个通知槽位（CubeMX 默认也是 1） */

#define configUSE_EVENT_GROUPS                   1   /* 事件组 */
#define configUSE_STREAM_BUFFERS                 1   /* 流缓冲区（含消息缓冲区） */
#define configUSE_SB_COMPLETED_CALLBACK          0   /* 流缓冲区写满/读空回调 */

/* 软件定时器 */
#define configUSE_TIMERS                         1
#define configTIMER_TASK_PRIORITY                ( configMAX_PRIORITIES - 1 ) /* 定时器守护任务的优先级 */
#define configTIMER_QUEUE_LENGTH                 32  /* 定时器命令队列长度 */
#define configTIMER_TASK_STACK_DEPTH             ( configMINIMAL_STACK_SIZE )

/* 不使用协程（Coroutine，一种很老的技术，现在基本没人用） */
#define configUSE_CO_ROUTINES                    0
#define configMAX_CO_ROUTINE_PRIORITIES          1

/* PC 模拟器不做低功耗（tickless） */
#define configUSE_TICKLESS_IDLE                  0

/*===========================================================================*
 *                          2. 内存管理
 *===========================================================================*/

/* 内核堆大小：PC 上内存管够，给 4MB 方便观察“任务到底用了多少栈” */
#define configTOTAL_HEAP_SIZE                    ( ( size_t ) ( 4 * 1024 * 1024 ) )

#define configSUPPORT_DYNAMIC_ALLOCATION         1   /* 允许 xTaskCreate 这种动态创建方式 */
#define configSUPPORT_STATIC_ALLOCATION          1   /* 允许 xTaskCreateStatic 这种静态创建方式 */
#define configSTACK_DEPTH_TYPE                   uint16_t

/* 打开静态创建后，内核会要求应用提供 vApplicationGetIdleTaskMemory() 和
 * vApplicationGetTimerTaskMemory()，用来给空闲任务 / 定时器守护任务分配内存。
 * FreeRTOS V11 起可以把它交给内核自己做（内核自带这两个函数的实现），
 * 这样 PC 模拟器不用额外写样板代码。
 * 如果你在 STM32 上想自己指定这两块内存（例如放进 CCM RAM），
 * 把下面这行改成 0，并自己实现那两个函数，详见 docs/13 章。 */
#define configKERNEL_PROVIDED_STATIC_MEMORY      1

/* 内存申请失败时的回调钩子（由 sim_core.c 提供 vApplicationMallocFailedHook） */
#define configUSE_MALLOC_FAILED_HOOK             1

/* PC 端每个任务是独立的 Windows 线程，栈由操作系统管理，所以无法做栈溢出检测 */
#define configCHECK_FOR_STACK_OVERFLOW           0

/*===========================================================================*
 *                          3. 调试与统计
 *===========================================================================*/

#define configUSE_IDLE_HOOK                      1   /* 空闲任务钩子（sim_core.c 用来降低 CPU 占用） */
#define configUSE_TICK_HOOK                      0   /* 节拍中断钩子 */
#define configUSE_DAEMON_TASK_STARTUP_HOOK       0

/* 以下三项打开后，vTaskList() 和 vTaskGetRunTimeStats() 才可用（docs/16 章） */
#define configUSE_TRACE_FACILITY                 1
#define configUSE_STATS_FORMATTING_FUNCTIONS     1
#define configGENERATE_RUN_TIME_STATS            1
#define configRUN_TIME_COUNTER_TYPE              unsigned long long

/* 这些 INCLUDE_xxx 决定哪些 API 会被编译进来。0 = 不编译（省空间），1 = 编译 */
#define INCLUDE_vTaskPrioritySet                 1
#define INCLUDE_uxTaskPriorityGet                1
#define INCLUDE_vTaskDelete                      1
#define INCLUDE_vTaskSuspend                     1
#define INCLUDE_xTaskDelayUntil                  1
#define INCLUDE_vTaskDelay                       1   /* vTaskDelay() 的开关（注意是 vTaskDelay，不是 xTaskDelay） */
#define INCLUDE_xTaskGetSchedulerState           1
#define INCLUDE_xTaskGetCurrentTaskHandle        1
#define INCLUDE_uxTaskGetStackHighWaterMark      1
#define INCLUDE_uxTaskGetStackHighWaterMark2     0
#define INCLUDE_xTaskGetIdleTaskHandle           1
#define INCLUDE_eTaskGetState                    1
#define INCLUDE_xTimerPendFunctionCall           1
#define INCLUDE_xTaskAbortDelay                  1
#define INCLUDE_xTaskGetHandle                   1
#define INCLUDE_xTaskResumeFromISR               1
#define INCLUDE_xQueueGetMutexHolder             1   /* 让 xSemaphoreGetMutexHolder() 可用 */

/*===========================================================================*
 *                          4. 其它
 *===========================================================================*/

/* 兼容老版本的 API 名称（例如 vTaskDelayUntil 的一些旧写法） */
#define configENABLE_BACKWARD_COMPATIBILITY      1

/* 用优化的“找最高优先级就绪任务”算法（基于位运算，更快） */
#define configUSE_PORT_OPTIMISED_TASK_SELECTION  1

/* 断言：表达式为假时，说明程序出现了严重错误，打印位置并停止运行 */
#define configASSERT( x )                        \
    do {                                        \
        if( ( x ) == 0 ) {                      \
            sim_assert_failed( __FILE__, __LINE__ ); \
        }                                       \
    } while( 0 )

#endif /* FREERTOS_CONFIG_H */
