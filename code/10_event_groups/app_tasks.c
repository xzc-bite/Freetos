/*
 * app_tasks.c —— 事件组：一次等多个条件
 * ---------------------------------------------------------------------------
 * 事件组可以理解成“一块公告板 + 一排小灯”：每个 bit 是一盏灯，
 * 谁都可以点亮(xEventGroupSetBits)，谁都可以等灯(xEventGroupWaitBits)。
 *
 * xEventGroupWaitBits(组, 要等的位, 退出时是否清零, 是否等齐所有位, 超时)
 *   第 4 个参数 pdTRUE  = “与”：所有位都亮才返回
 *   第 4 个参数 pdFALSE = “或”：任意一位亮就返回
 *   第 3 个参数 pdTRUE  = 返回时自动把这些位清掉（常用于一次性事件）
 *
 * xEventGroupSync() 更特别：置上自己的位，然后等所有人的位都到齐，
 * 常用于“三个任务都初始化完了再一起开跑”的集合点。
 */

#include "FreeRTOS.h"
#include "task.h"
#include "event_groups.h"

#include <stdint.h>

#include "app_config.h"
#include "app_tasks.h"
#include "bsp_debug.h"

void InitTask( void * arg )
{
    /* 用 uintptr_t 过渡：64 位平台上指针是 8 字节，不能直接转 uint32_t */
    EventBits_t bit = ( EventBits_t ) ( uintptr_t ) arg;

    /* 三个模块故意用不同的延时，模拟开机自检有快有慢 */
    if( bit == BIT_MOTOR_READY )
    {
        vTaskDelay( pdMS_TO_TICKS( 1000U ) );
    }
    else if( bit == BIT_COMM_READY )
    {
        vTaskDelay( pdMS_TO_TICKS( 1600U ) );
    }
    else
    {
        vTaskDelay( pdMS_TO_TICKS( 400U ) );
    }

    ( void ) xEventGroupSetBits( g_boot_events, bit );
    BSP_LOG( "INIT", "module ready, set bit 0x%02lx", ( unsigned long ) bit );

    vTaskDelete( NULL );
}

void CoordinatorTask( void * arg )
{
    EventBits_t bits;

    ( void ) arg;

    BSP_LOG( "COORD", "waiting for ALL 3 ready bits (AND)..." );

    /* 等齐 3 个位；超时 5 秒；返回前把这 3 位清零 */
    bits = xEventGroupWaitBits( g_boot_events, ALL_READY_BITS,
                                pdTRUE, pdTRUE, pdMS_TO_TICKS( 5000U ) );

    if( ( bits & ALL_READY_BITS ) == ALL_READY_BITS )
    {
        BSP_LOG( "COORD", "all modules ready -> robot can start!" );
    }
    else
    {
        BSP_LOG( "COORD", "TIMEOUT, bits=0x%02lx", ( unsigned long ) bits );
    }

    vTaskDelete( NULL );
}

void AlarmInjectorTask( void * arg )
{
    ( void ) arg;

    vTaskDelay( pdMS_TO_TICKS( 3000U ) );
    ( void ) xEventGroupSetBits( g_boot_events, BIT_LOW_BATTERY );
    BSP_LOG( "INJECT", "low battery alarm raised" );

    vTaskDelay( pdMS_TO_TICKS( 1500U ) );
    ( void ) xEventGroupSetBits( g_boot_events, BIT_OVERHEAT );
    BSP_LOG( "INJECT", "overheat alarm raised" );

    vTaskDelete( NULL );
}

void AlarmTask( void * arg )
{
    EventBits_t bits;
    uint32_t    n = 0U;

    ( void ) arg;

    for( ;; )
    {
        /* “或”等待：任何一个报警位亮就返回，并把该位清掉（pdTRUE） */
        bits = xEventGroupWaitBits( g_boot_events, ANY_ALARM_BITS,
                                    pdTRUE, pdFALSE, portMAX_DELAY );
        n++;

        BSP_LOG( "ALARM", "alarm #%lu: %s (bits=0x%02lx)",
                 ( unsigned long ) n,
                 ( bits & BIT_OVERHEAT ) ? "OVERHEAT" : "LOW_BATTERY",
                 ( unsigned long ) bits );
    }
}

void SyncTask( void * arg )
{
    EventBits_t my_bit = ( EventBits_t ) ( uintptr_t ) arg;
    const char * name  = pcTaskGetName( NULL );
    uint32_t     delay_ms;

    /* 三个人到达集合点的时间不同 */
    delay_ms = ( my_bit == BIT_SYNC_A ) ? 200U :
               ( my_bit == BIT_SYNC_B ) ? 1200U : 2200U;

    vTaskDelay( pdMS_TO_TICKS( delay_ms ) );
    BSP_LOG( name, "arrived at rendezvous, waiting for others..." );

    /* 置上自己的位，然后等所有位到齐。最后一个人到达时，三个任务会同时被唤醒 */
    ( void ) xEventGroupSync( g_sync_events, my_bit, ALL_SYNC_BITS, portMAX_DELAY );

    BSP_LOG( name, "ALL arrived -> go together!" );
    vTaskDelete( NULL );
}
