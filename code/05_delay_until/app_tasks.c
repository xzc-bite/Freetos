/*
 * app_tasks.c —— vTaskDelay() 与 vTaskDelayUntil() 的正面对决
 * ---------------------------------------------------------------------------
 * vTaskDelay(100)          = “从现在起睡 100ms”
 *      -> 实际周期 = 干活时间 + 100ms = 20 + 100 = 120ms，越跑越慢（漂移）
 *
 * vTaskDelayUntil(&t,100)  = “保证 next_wake = 上次目标时刻 + 100ms”
 *      -> 干活花掉的 20ms 会从睡眠里扣掉，周期始终是 100ms
 *
 * 做 PID 控制、IMU 采样、电机闭环时，周期不稳会让控制效果变差，
 * 所以“周期性任务”一律用 vTaskDelayUntil()。
 */

#include "FreeRTOS.h"
#include "task.h"

#include "app_config.h"
#include "app_tasks.h"
#include "bsp_debug.h"

/* 模拟“干活”：忙等 WORKLOAD_MS 毫秒。
 * 真实的干活是读传感器、算 PID、发控制量；这里为了效果稳定用忙等代替。 */
static void prv_do_work( void )
{
    TickType_t start = xTaskGetTickCount();

    while( ( xTaskGetTickCount() - start ) < pdMS_TO_TICKS( WORKLOAD_MS ) )
    {
        /* 假装在计算 */
    }
}

void DriftTask( void * arg )
{
    uint32_t     i;
    TickType_t   now;
    TickType_t   previous = 0U;
    TickType_t   first    = 0U;
    TickType_t   last     = 0U;

    ( void ) arg;

    BSP_LOG( "DRIFT", "started: vTaskDelay(%u ms) + %u ms work",
             ( unsigned int ) PERIOD_MS, ( unsigned int ) WORKLOAD_MS );

    for( i = 1U; i <= TOTAL_CYCLES; i++ )
    {
        prv_do_work();                       /* 先干活 */
        now = xTaskGetTickCount();

        if( i == 1U )
        {
            first = now;
        }
        last = now;    /* 记下最后一个周期的开始时刻，用来算平均周期 */

        BSP_LOG( "DRIFT", "cycle %2lu  t=%5lu ms  delta=%3lu ms",
                 ( unsigned long ) i,
                 ( unsigned long ) now,
                 ( unsigned long ) ( ( i == 1U ) ? 0U : ( now - previous ) ) );
        previous = now;

        /* 从“此刻”再睡 100ms —— 干活的 20ms 被白白加进了周期 */
        vTaskDelay( pdMS_TO_TICKS( PERIOD_MS ) );
    }

    /* 第 1 轮到第 N 轮之间只有 N-1 个完整周期，所以除以 (总数 - 1) */
    BSP_LOG( "DRIFT", "SUMMARY: %lu cycles, average period=%lu ms (target %u ms)",
             ( unsigned long ) TOTAL_CYCLES,
             ( unsigned long ) ( ( last - first ) / ( TOTAL_CYCLES - 1U ) ),
             ( unsigned int ) PERIOD_MS );

    /* 任务也是死循环。这里只是演示结束，实际项目里请让它继续阻塞等待事件，
     * 或者调用 vTaskDelete(NULL) 把自己删掉。 */
    for( ;; )
    {
        vTaskDelay( pdMS_TO_TICKS( 1000U ) );
    }
}

void ExactTask( void * arg )
{
    uint32_t     i;
    TickType_t   now;
    TickType_t   last_wake;
    TickType_t   previous = 0U;
    TickType_t   first    = 0U;
    TickType_t   last     = 0U;

    ( void ) arg;

    /* ★ 使用 vTaskDelayUntil 的标准起手式：进入循环前先记一次当前 tick */
    last_wake = xTaskGetTickCount();

    BSP_LOG( "EXACT", "started: vTaskDelayUntil(&t, %u ms) + %u ms work",
             ( unsigned int ) PERIOD_MS, ( unsigned int ) WORKLOAD_MS );

    for( i = 1U; i <= TOTAL_CYCLES; i++ )
    {
        prv_do_work();
        now = xTaskGetTickCount();

        if( i == 1U )
        {
            first = now;
        }
        last = now;

        BSP_LOG( "EXACT", "cycle %2lu  t=%5lu ms  delta=%3lu ms",
                 ( unsigned long ) i,
                 ( unsigned long ) now,
                 ( unsigned long ) ( ( i == 1U ) ? 0U : ( now - previous ) ) );
        previous = now;

        /* 参数是“上一次希望醒来的时刻”的地址，函数内部会自动把它累加一个周期。
         * 即使本次干活超时了，它也不会把以后的周期全部顺延（会自动追赶）。 */
        vTaskDelayUntil( &last_wake, pdMS_TO_TICKS( PERIOD_MS ) );
    }

    BSP_LOG( "EXACT", "SUMMARY: %lu cycles, average period=%lu ms (target %u ms)",
             ( unsigned long ) TOTAL_CYCLES,
             ( unsigned long ) ( ( last - first ) / ( TOTAL_CYCLES - 1U ) ),
             ( unsigned int ) PERIOD_MS );

    for( ;; )
    {
        vTaskDelay( pdMS_TO_TICKS( 1000U ) );
    }
}
