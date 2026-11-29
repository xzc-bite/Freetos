/*
 * app_tasks.c —— 二值信号量 / 计数信号量
 * ---------------------------------------------------------------------------
 * 信号量只传“事件发生了”，不传数据本身：
 *   二值信号量 = 只有一个格子的信箱，值只能是 0 或 1（常用于 中断 -> 任务 的同步）
 *   计数信号量 = 有 N 个格子，可以累积 N 次事件（常用于“资源池 / 生产消费计数”）
 *
 * ★ 重要：二值信号量不记次数！连按 3 下但任务还没来得及取，最后只算 1 次。
 *   需要记住次数就用计数信号量，或者用队列。
 */

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

#include <stdint.h>

#include "app_config.h"
#include "app_tasks.h"
#include "bsp_debug.h"
#include "bsp_key.h"

static volatile uint32_t g_key_events = 0U;   /* ISR 一共发出了多少次按键通知 */
static int               s_last_level = 0;    /* 上一次扫描到的电平，做边沿检测 */

BaseType_t app_key_scan_isr( void )
{
    BaseType_t woken = pdFALSE;
    int        level = bsp_key_is_pressed();

    /* 只在“松开 -> 按下”的那一次给信号量，否则按住 150ms 会连发 15 次 */
    if( ( level != 0 ) && ( s_last_level == 0 ) )
    {
        g_key_events++;
        ( void ) xSemaphoreGiveFromISR( g_key_semaphore, &woken );
    }
    s_last_level = level;

    return woken;
}

void WorkerTask( void * arg )
{
    uint32_t handled = 0U;

    ( void ) arg;

    BSP_LOG( "WORKER", "started, blocked until a key event arrives" );

    for( ;; )
    {
        /* 没事件就一直阻塞，不消耗 CPU；这正是 RTOS 相对裸机轮询的优势 */
        if( xSemaphoreTake( g_key_semaphore, portMAX_DELAY ) == pdTRUE )
        {
            handled++;
            BSP_LOG( "WORKER", "key event #%lu (ISR sent %lu), slow work starts",
                     ( unsigned long ) handled,
                     ( unsigned long ) g_key_events );

            /* 模拟“处理很慢”：这期间又来了按键，二值信号量只能记住 1 次，
             * 多余的会丢掉。观察 ISR sent 与 handled 的差值。 */
            vTaskDelay( pdMS_TO_TICKS( WORKER_BUSY_MS ) );
        }
    }
}

void ProducerTask( void * arg )
{
    uint32_t produced = 0U;
    BaseType_t ret;

    ( void ) arg;

    for( ;; )
    {
        produced++;

        /* 给一个令牌；计数满了会返回 pdFALSE（不会阻塞，因为超时是 0） */
        ret = xSemaphoreGive( g_token_semaphore );

        BSP_LOG( "PRODUCER", "give #%lu -> %s, count=%u",
                 ( unsigned long ) produced,
                 ( ret == pdTRUE ) ? "ok" : "FULL (overflow!)",
                 ( unsigned int ) uxSemaphoreGetCount( g_token_semaphore ) );

        vTaskDelay( pdMS_TO_TICKS( PRODUCER_TASK_PERIOD_MS ) );
    }
}

void ConsumerTask( void * arg )
{
    uint32_t consumed = 0U;

    ( void ) arg;

    for( ;; )
    {
        /* 超时写 0：没令牌就立刻返回，不做无谓等待 */
        if( xSemaphoreTake( g_token_semaphore, 0 ) == pdTRUE )
        {
            consumed++;
            BSP_LOG( "CONSUMER", "take #%lu, remaining=%u",
                     ( unsigned long ) consumed,
                     ( unsigned int ) uxSemaphoreGetCount( g_token_semaphore ) );
        }
        else
        {
            BSP_LOG( "CONSUMER", "no token available right now" );
        }

        vTaskDelay( pdMS_TO_TICKS( CONSUMER_TASK_PERIOD_MS ) );
    }
}
