/*
 * app_start.c —— 创建三个软件定时器和一个喂狗任务
 * ---------------------------------------------------------------------------
 * 注意：xTimerCreate() 只是“造好闹钟”，闹钟默认处于休眠(dormant)状态，
 *       必须再调用 xTimerStart() 才会开始计时。
 */

#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"

#include "app_config.h"
#include "app_start.h"
#include "app_tasks.h"
#include "bsp_debug.h"

TimerHandle_t g_watchdog_timer = NULL;

/* 被 xTimerPendFunctionCall 挂起的函数（原型要先声明，后面才能引用） */
static void prv_deferred_work( void * arg1, uint32_t arg2 );

/* 一次性定时器的回调：只响一次 */
static void prv_one_shot_cb( TimerHandle_t timer )
{
    ( void ) timer;

    BSP_LOG( "ONESHOT", "fired once at t=%lu ms (auto-reload = pdFALSE)",
             ( unsigned long ) xTaskGetTickCount() );

    /* 回调运行在“定时器守护任务”里，不能做耗时工作。
     * 真要干重活，用 xTimerPendFunctionCall() 把函数挂到守护任务队列里稍后执行，
     * 或者干脆发通知让普通任务去做（推荐）。 */
    ( void ) xTimerPendFunctionCall( prv_deferred_work, NULL, 42U, 0U );
}

/* 周期定时器回调：统计响了几次，中途改周期、最后停掉自己 */
static void prv_periodic_cb( TimerHandle_t timer )
{
    uint32_t count = ( uint32_t ) ( uintptr_t ) pvTimerGetTimerID( timer );

    count++;
    vTimerSetTimerID( timer, ( void * ) ( uintptr_t ) count );

    BSP_LOG( "PERIOD", "tick #%lu", ( unsigned long ) count );

    if( count == 8U )
    {
        /* 动态改周期：从 500ms 改成 250ms，0 表示“命令队列满了不等” */
        ( void ) xTimerChangePeriod( timer, pdMS_TO_TICKS( PERIODIC_FAST_MS ), 0U );
        BSP_LOG( "PERIOD", "period changed to %u ms", ( unsigned int ) PERIODIC_FAST_MS );
    }
    else if( count == PERIODIC_STOP_AT )
    {
        ( void ) xTimerStop( timer, 0U );
        BSP_LOG( "PERIOD", "stopped myself" );
    }
}

/* 看门狗：一旦真的超时，说明有一段时间没人喂狗了 */
static void prv_watchdog_cb( TimerHandle_t timer )
{
    ( void ) timer;

    BSP_LOG( "WATCHDOG", "*** TIMEOUT: nobody fed me for %u ms ***",
             ( unsigned int ) WATCHDOG_MS );
}

static void prv_deferred_work( void * arg1, uint32_t arg2 )
{
    ( void ) arg1;
    BSP_LOG( "PENDED", "deferred function ran, arg2=%lu", ( unsigned long ) arg2 );
}

void app_start( void )
{
    TimerHandle_t one_shot;
    TimerHandle_t periodic;
    BaseType_t    ret;

    bsp_debug_init();

    one_shot = xTimerCreate( "oneshot", pdMS_TO_TICKS( ONE_SHOT_MS ),
                             pdFALSE, NULL, prv_one_shot_cb );
    configASSERT( one_shot != NULL );

    periodic = xTimerCreate( "periodic", pdMS_TO_TICKS( PERIODIC_MS ),
                             pdTRUE, ( void * ) 0, prv_periodic_cb );
    configASSERT( periodic != NULL );

    g_watchdog_timer = xTimerCreate( "watchdog", pdMS_TO_TICKS( WATCHDOG_MS ),
                                     pdFALSE, NULL, prv_watchdog_cb );
    configASSERT( g_watchdog_timer != NULL );

    configASSERT( xTimerStart( one_shot, 0U ) == pdPASS );
    configASSERT( xTimerStart( periodic, 0U ) == pdPASS );
    configASSERT( xTimerStart( g_watchdog_timer, 0U ) == pdPASS );

    ret = xTaskCreate( FeederTask, "feeder", FEEDER_TASK_STACK_SIZE,
                       NULL, FEEDER_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );

    BSP_LOG( "APP", "3 software timers started; daemon task priority = %u",
             ( unsigned int ) configTIMER_TASK_PRIORITY );
}
