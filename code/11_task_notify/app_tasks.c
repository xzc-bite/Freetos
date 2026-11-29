/*
 * app_tasks.c —— 任务通知：FreeRTOS 里最轻、最快的通信方式
 * ---------------------------------------------------------------------------
 * 每个任务自带一个 32 位的“通知值”，不需要额外创建队列/信号量，
 * 因此省内存、速度快（官方说比二值信号量快约 45%）。
 *
 * 四种常用动作(eNotifyAction)：
 *   eSetValueWithOverwrite  直接写一个值，旧值覆盖掉（本实验用）
 *   eSetBits                按位或，适合当“事件标志组”用
 *   eIncrement              值 +1，配合 ulTaskNotifyTake() 当计数信号量用
 *   eNoAction               只通知，不改值（vTaskNotifyGiveFromISR 就是它）
 *
 * 局限：通知是“发给某一个确定的任务”的，一个值只有 32 位，
 *       不能像队列那样缓存一串数据，也不支持多个任务同时等同一个通知。
 */

#include "FreeRTOS.h"
#include "task.h"

#include <stdint.h>

#include "app_config.h"
#include "app_tasks.h"
#include "bsp_debug.h"

static volatile uint32_t g_irq_count = 0U;

BaseType_t app_irq_isr( void )
{
    BaseType_t woken = pdFALSE;
    uint32_t   cmd;

    g_irq_count++;

    if( ( g_irq_count % IRQ_NOTIFY_EVERY ) == 0U )
    {
        /* 三条命令轮流发：0x10=采样, 0x20=校准, 0x30=上报 */
        cmd = 0x10U + ( ( g_irq_count / IRQ_NOTIFY_EVERY ) % 3U ) * 0x10U;

        /* eSetValueWithOverwrite：新命令直接覆盖还没来得及读的旧命令。
         * 如果希望“一个都不丢”，就应该改用队列（第 07 章）。 */
        ( void ) xTaskNotifyFromISR( g_worker_task, cmd,
                                     eSetValueWithOverwrite, &woken );
    }

    return woken;
}

void WorkerTask( void * arg )
{
    uint32_t value = 0U;
    uint32_t n     = 0U;

    ( void ) arg;

    BSP_LOG( "WORKER", "waiting for 32-bit command values..." );

    for( ;; )
    {
        /* xTaskNotifyWait(进入时清除的位, 退出时清除的位, 值存到哪, 超时)
         * 两个 0 表示“不动通知值的位”，只把值读出来。 */
        if( xTaskNotifyWait( 0U, 0U, &value, portMAX_DELAY ) == pdTRUE )
        {
            n++;
            BSP_LOG( "WORKER", "cmd #%lu = 0x%02lx (%s)",
                     ( unsigned long ) n,
                     ( unsigned long ) value,
                     ( value == 0x10U ) ? "sample" :
                     ( value == 0x20U ) ? "calibrate" : "report" );
        }
    }
}

void CounterTask( void * arg )
{
    uint32_t count;

    ( void ) arg;

    for( ;; )
    {
        /* pdTRUE = 取到后把计数清零并返回清零前的值，正好当“一批事件”用。
         * 若用 pdFALSE，则每次只减 1，等价于计数信号量。 */
        count = ulTaskNotifyTake( pdTRUE, portMAX_DELAY );
        BSP_LOG( "COUNTER", "got a burst of %lu notifications in one take",
                 ( unsigned long ) count );
    }
}

void ProducerTask( void * arg )
{
    uint32_t round = 0U;
    uint32_t i;

    ( void ) arg;

    for( ;; )
    {
        vTaskDelay( pdMS_TO_TICKS( PRODUCER_PERIOD_MS ) );
        round++;

        /* 连发 3 次：CounterTask 一次就能取到 “3” —— 通知值可以累加 */
        for( i = 0U; i < PRODUCER_BURST; i++ )
        {
            ( void ) xTaskNotifyGive( g_counter_task );
        }
        BSP_LOG( "PRODUCER", "round %lu: sent %u notifications (no queue created)",
                 ( unsigned long ) round, ( unsigned int ) PRODUCER_BURST );
    }
}
