/*
 * app_tasks.c —— 怎么“看见”一个 FreeRTOS 系统
 * ---------------------------------------------------------------------------
 * 三个调试神器（需要 docs/17 里的几个 config 开关打开）：
 *   vTaskList()              任务名 / 状态 / 优先级 / 剩余栈 / 编号
 *   vTaskGetRunTimeStats()   每个任务占用 CPU 的百分比
 *   uxTaskGetStackHighWaterMark()  历史最小剩余栈，用来定栈大小
 *
 * 还有一个土办法：在空闲任务钩子(vApplicationIdleHook)里计数，
 * 空闲循环跑得越多说明 CPU 越闲。本实验用 app_idle_hook() 演示。
 */

#include "FreeRTOS.h"
#include "task.h"

#include <stdint.h>
#include <stdio.h>

#include "app_config.h"
#include "app_tasks.h"
#include "bsp_debug.h"
#include "sim_api.h"

static volatile uint32_t g_idle_loops = 0U;

void app_idle_hook( void )
{
    g_idle_loops++;
}

void StatsTask( void * arg )
{
    char     buf[ STATS_BUFFER_SIZE ];
    uint32_t idle_now;
    uint32_t idle_delta;
    uint32_t idle_last = 0U;
    uint32_t round     = 0U;

    ( void ) arg;

    for( ;; )
    {
        vTaskDelay( pdMS_TO_TICKS( STATS_PERIOD_MS ) );
        round++;

        /* 1. 任务列表：R=运行 B=阻塞 S=挂起 */
        buf[ 0 ] = '\0';
        vTaskList( buf );
        sim_print( "\r\n===== Task list (round %lu) =====\r\n%s", ( unsigned long ) round, buf );

        /* 2. CPU 占用统计。数值来自高精度计数器，反映的是“相对比例”，
         *    在 Windows 上会受其它进程影响，看趋势即可，别当精确值。 */
        buf[ 0 ] = '\0';
        vTaskGetRunTimeStats( buf );
        sim_print( "===== Run time stats =====\r\n%s", buf );

        /* 3. 栈高水位：越接近 0 越危险，建议留 30% 以上余量 */
        sim_print( "===== Stack high water mark =====\r\n"
                   "  stats=%u  busy=%u  worker=%u  (words)\r\n",
                   ( unsigned int ) uxTaskGetStackHighWaterMark( NULL ),
                   ( unsigned int ) uxTaskGetStackHighWaterMark( xTaskGetHandle( "busy" ) ),
                   ( unsigned int ) uxTaskGetStackHighWaterMark( xTaskGetHandle( "worker" ) ) );

        /* 4. 空闲循环次数：两段之间差值越大，说明 CPU 越闲 */
        idle_now   = g_idle_loops;
        idle_delta = idle_now - idle_last;
        idle_last  = idle_now;
        sim_print( "  idle-hook loops in last %u ms = %lu\r\n",
                   ( unsigned int ) STATS_PERIOD_MS,
                   ( unsigned long ) idle_delta );
        sim_print( "  free heap = %u bytes\r\n",
                   ( unsigned int ) xPortGetFreeHeapSize() );
    }
}

void BusyTask( void * arg )
{
    TickType_t start;

    ( void ) arg;

    for( ;; )
    {
        vTaskDelay( pdMS_TO_TICKS( BUSY_PERIOD_MS ) );

        BSP_LOG( "BUSY", "burning CPU for %u ms (watch the run-time stats)",
                 ( unsigned int ) BUSY_HOLD_MS );
        start = xTaskGetTickCount();
        while( ( xTaskGetTickCount() - start ) < pdMS_TO_TICKS( BUSY_HOLD_MS ) )
        {
            /* 空转 */
        }
    }
}

void WorkerTask( void * arg )
{
    uint32_t n = 0U;

    ( void ) arg;

    for( ;; )
    {
        n++;
        BSP_LOG( "WORKER", "normal work #%lu", ( unsigned long ) n );
        vTaskDelay( pdMS_TO_TICKS( WORKER_PERIOD_MS ) );
    }
}
