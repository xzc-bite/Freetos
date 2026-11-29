/*
 * app_tasks.c —— 队列：中断采集、任务处理
 * ---------------------------------------------------------------------------
 * 队列是 FreeRTOS 里最常用的“任务间传数据”的工具：
 *   - 先进先出(FIFO)；
 *   - 传的是“值拷贝”，不是指针（局部变量发完就失效也没关系）；
 *   - 队列满时发送方可以阻塞等待，队列空时接收方可以阻塞等待；
 *   - 中断里必须用 xQueueSendFromISR()，不能用 xQueueSend()。
 */

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include <stdint.h>

#include "app_config.h"
#include "app_tasks.h"
#include "bsp_debug.h"

static volatile uint32_t g_produced = 0U;   /* 中断成功放进队列多少个 */
static volatile uint32_t g_dropped = 0U;   /* 队列满、丢掉了多少个 */

BaseType_t app_sample_isr( void )
{
    BaseType_t     woken = pdFALSE;
    BaseType_t     ret;
    sensor_sample_t sample;                 /* 局部变量！拷贝进队列后随便失效 */

    /* ISR 里不能读 xTaskGetTickCount()，要用 FromISR 版本 */
    sample.tick  = xTaskGetTickCountFromISR();
    sample.value = ( uint16_t ) ( 1000U + ( g_produced % 100U ) );

    ret = xQueueSendFromISR( g_sensor_queue, &sample, &woken );

    if( ret == pdPASS )
    {
        g_produced++;
    }
    else
    {
        /* 队列满了：真实项目里要点个错误灯或计数，绝不能死等 */
        g_dropped++;
    }

    return woken;
}

void ProcessTask( void * arg )
{
    sensor_sample_t sample;
    uint32_t        received = 0U;
    uint32_t        sum      = 0U;

    ( void ) arg;

    BSP_LOG( "PROCESS", "started, waiting for samples..." );

    for( ;; )
    {
        /* 队列空时最多阻塞 100ms。阻塞期间不占 CPU，这是 RTOS 的精髓。
         * 第三个参数如果写 portMAX_DELAY，就是“没数据就永远等”。 */
        if( xQueueReceive( g_sensor_queue, &sample,
                           pdMS_TO_TICKS( PROCESS_WAIT_MS ) ) == pdTRUE )
        {
            received++;
            sum += sample.value;

            if( ( received % REPORT_EVERY ) == 0U )
            {
                BSP_LOG( "PROCESS", "%lu samples, avg=%lu, pending=%u, dropped=%lu",
                         ( unsigned long ) received,
                         ( unsigned long ) ( sum / REPORT_EVERY ),
                         ( unsigned int ) uxQueueMessagesWaiting( g_sensor_queue ),
                         ( unsigned long ) g_dropped );
                sum = 0U;
            }
        }
        else
        {
            BSP_LOG( "PROCESS", "queue empty for 100 ms" );
        }
    }
}

void HogTask( void * arg )
{
    TickType_t start;

    ( void ) arg;

    vTaskDelay( pdMS_TO_TICKS( HOG_TASK_AT_MS ) );

    BSP_LOG( "HOG", "I occupy the CPU for %u ms (higher priority than PROCESS)",
             ( unsigned int ) HOG_TASK_HOLD_MS );

    start = xTaskGetTickCount();
    while( ( xTaskGetTickCount() - start ) < pdMS_TO_TICKS( HOG_TASK_HOLD_MS ) )
    {
        /* 霸占 CPU：消费者没机会取数据，8 个队列格子很快被塞满 */
    }

    BSP_LOG( "HOG", "released; dropped samples so far = %lu",
             ( unsigned long ) g_dropped );

    /* 干完一次就一直阻塞，不再干扰后面的观察 */
    for( ;; )
    {
        vTaskDelay( pdMS_TO_TICKS( 1000U ) );
    }
}
