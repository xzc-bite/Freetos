/*
 * app_tasks.c —— 喂狗任务：演示 xTimerReset() 的用法
 * ---------------------------------------------------------------------------
 * 软件定时器的所有回调都跑在“定时器守护任务”(Timer Service / Daemon Task)里。
 * 因此回调里绝对不能 vTaskDelay()、不能等信号量、不能做耗时计算 ——
 * 否则整个系统的所有软件定时器都会被你一个人拖住。
 *
 * 一次性定时器 + xTimerReset() 是嵌入式里非常常见的“超时检测”套路：
 * 每收到一次心跳就重置一次定时器，一旦很久没心跳，定时器就会响。
 */

#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"

#include <stdint.h>

#include "app_config.h"
#include "app_tasks.h"
#include "bsp_debug.h"

void FeederTask( void * arg )
{
    uint32_t elapsed;
    uint32_t feeds = 0U;
    int      silent = 0;

    ( void ) arg;

    for( ;; )
    {
        elapsed = ( uint32_t ) xTaskGetTickCount();

        /* 第 4.0 ~ 5.2 秒之间故意停止喂狗，让看门狗超时报警 */
        if( ( elapsed >= FEED_STOP_AT_MS ) && ( elapsed < FEED_RESUME_AT_MS ) )
        {
            if( silent == 0 )
            {
                silent = 1;
                BSP_LOG( "FEEDER", "going silent on purpose..." );
            }
        }
        else
        {
            if( silent != 0 )
            {
                silent = 0;
                BSP_LOG( "FEEDER", "resume feeding" );
            }

            /* xTimerReset：把一次性定时器重新拨回 WATCHDOG_MS，
             * 已经启动的定时器用 Reset，未启动的才用 Start。 */
            ( void ) xTimerReset( g_watchdog_timer, 0U );
            feeds++;

            if( ( feeds % 8U ) == 0U )
            {
                BSP_LOG( "FEEDER", "fed %lu times so far", ( unsigned long ) feeds );
            }
        }

        vTaskDelay( pdMS_TO_TICKS( FEED_PERIOD_MS ) );
    }
}
