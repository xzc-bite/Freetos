/*
 * app_tasks.c —— 任务状态、优先级、时间片、挂起与恢复
 * ---------------------------------------------------------------------------
 * 一个任务在任意时刻只可能处于下面几种状态之一：
 *
 *   运行(Running)   正在占用 CPU
 *   就绪(Ready)     什么都准备好了，只是有更高优先级的任务在跑
 *   阻塞(Blocked)   在等时间(vTaskDelay)或等事件(队列/信号量)，不占 CPU
 *   挂起(Suspended) 被 vTaskSuspend() 强制“冻结”，只能靠 vTaskResume() 唤醒
 *
 * ★ 最重要的观念：阻塞态是“好事”。一个不会阻塞的高优先级任务，
 *   会让所有低优先级任务永远饿死。
 */

#include "FreeRTOS.h"
#include "task.h"

#include "app_config.h"
#include "app_tasks.h"
#include "bsp_debug.h"
#include "bsp_led.h"

/* 把状态枚举翻译成中文，方便看懂观察员打印出来的表格 */
static const char * prv_state_name( eTaskState state )
{
    switch( state )
    {
        case eRunning:   return "Running  ";
        case eReady:     return "Ready    ";
        case eBlocked:   return "Blocked  ";
        case eSuspended: return "Suspended";
        case eDeleted:   return "Deleted  ";
        default:         return "Invalid  ";
    }
}

/* 忙等一小段时间：只为了让“时间片轮转”看得见，实际项目里不要这么写 */
static void prv_busy_ms( uint32_t ms )
{
    TickType_t start = xTaskGetTickCount();

    while( ( xTaskGetTickCount() - start ) < pdMS_TO_TICKS( ms ) )
    {
        /* 空转，什么也不做 */
    }
}

void BlinkTask( void * arg )
{
    uint32_t count = 0U;
    uint32_t i;

    ( void ) arg;

    BSP_LOG( "BLINK", "started, prio=%u", ( unsigned int ) uxTaskPriorityGet( NULL ) );

    /* 开场先和 printer 一起跑一小段“不阻塞”的代码。
     * 两个任务优先级相同、又都没睡，内核就按时间片(1 个 tick)轮流执行，
     * 于是下面 5 行会和 printer 的 5 行交织出现 —— 这就是时间片轮转。 */
    for( i = 0U; i < 5U; i++ )
    {
        BSP_LOG( "BLINK", "slice demo, line %lu", ( unsigned long ) ( i + 1U ) );
        prv_busy_ms( 2U );
    }

    for( ;; )
    {
        count++;
        bsp_led_toggle();
        BSP_LOG( "BLINK", "toggle #%lu", ( unsigned long ) count );

        /* 阻塞 500ms：这段时间 CPU 会去干别的活，本任务处于 Blocked */
        vTaskDelay( pdMS_TO_TICKS( BLINK_TASK_PERIOD_MS ) );
    }
}

void PrinterTask( void * arg )
{
    uint32_t round = 0U;
    uint32_t i;

    ( void ) arg;

    BSP_LOG( "PRINT", "started, SAME priority as blink -> time slicing" );

    /* 与 BlinkTask 开场的那段同时运行，注意观察日志里两组 line 是否交错 */
    for( i = 0U; i < 5U; i++ )
    {
        BSP_LOG( "PRINT", "slice demo, line %lu", ( unsigned long ) ( i + 1U ) );
        prv_busy_ms( 2U );
    }

    for( ;; )
    {
        round++;

        /* 连着打印 3 行、中间不主动让出 CPU。
         * 因为 printer 和 blink 同为优先级 2，内核会按时间片(1 个 tick)轮流给它们 CPU，
         * 所以你会看到两组的打印交织在一起，而不是 printer 一口气打完 3 行。 */
        for( i = 0U; i < 3U; i++ )
        {
            BSP_LOG( "PRINT", "round %lu, line %lu", ( unsigned long ) round, ( unsigned long ) ( i + 1U ) );
            prv_busy_ms( 3U );
        }

        vTaskDelay( pdMS_TO_TICKS( PRINTER_TASK_PERIOD_MS ) );
    }
}

void MonitorTask( void * arg )
{
    uint32_t cycle = 0U;

    ( void ) arg;

    BSP_LOG( "MON", "started, I am the highest priority task" );

    for( ;; )
    {
        cycle++;

        /* eTaskGetState() 让我们“看见”其它任务此刻的状态（调试利器） */
        BSP_LOG( "MON", "cycle %lu | blink=%s printer=%s",
                 ( unsigned long ) cycle,
                 prv_state_name( eTaskGetState( g_blink_task ) ),
                 prv_state_name( eTaskGetState( g_printer_task ) ) );

        /* 第 3 秒把 printer 挂起：它连阻塞都不算了，完全不参与调度 */
        if( cycle == 3U )
        {
            vTaskSuspend( g_printer_task );
            BSP_LOG( "MON", ">>> vTaskSuspend(printer): it freezes immediately" );
        }

        /* 第 6 秒恢复：注意恢复后它不会补上被挂起期间错过的周期 */
        if( cycle == 6U )
        {
            vTaskResume( g_printer_task );
            BSP_LOG( "MON", ">>> vTaskResume(printer): back to work" );
        }

        vTaskDelay( pdMS_TO_TICKS( MONITOR_TASK_PERIOD_MS ) );
    }
}
