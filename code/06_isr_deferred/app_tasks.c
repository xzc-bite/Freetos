/*
 * app_tasks.c —— 中断只负责“通知”，真正的活交给任务做
 * ---------------------------------------------------------------------------
 * 这是嵌入式里最重要的一条设计准则：中断服务函数(ISR)要短、要快。
 *
 *   ISR 里能做的：清标志、读一个字节、给 FromISR 版的 API 发通知
 *   ISR 里不能做：printf / BSP_LOG、vTaskDelay、malloc、耗时的计算、拿互斥量
 *
 * 关键参数 xHigherPriorityTaskWoken：
 *   FromISR 版 API 如果唤醒了一个比当前任务优先级更高的任务，会把它置为 pdTRUE；
 *   ISR 退出时把这个值交给 portYIELD_FROM_ISR()，就能“一出中断立刻切到高优先级任务”，
 *   而不是傻等下一个 tick。在 PC 模拟器里，BSP 把这个值作为钩子函数的返回值来传递。
 */

#include "FreeRTOS.h"
#include "task.h"

#include <stdint.h>

#include "app_config.h"
#include "app_tasks.h"
#include "bsp_debug.h"

/* ISR 和任务共享的计数器。被中断改写、被任务读取，所以加 volatile。 */
static volatile uint32_t g_irq_count   = 0U;
static volatile uint32_t g_notify_count = 0U;

BaseType_t app_timer_isr( void )
{
    BaseType_t woken = pdFALSE;

    g_irq_count++;

    /* 每 25 次中断(0.5s)才通知一次任务，模拟“攒够一批数据再处理” */
    if( ( g_irq_count % ISR_NOTIFY_EVERY ) == 0U )
    {
        g_notify_count++;

        /* vTaskNotifyGiveFromISR：最轻量的“从中断通知任务”方式。
         * 注意：只能用带 FromISR 后缀的 API！ */
        vTaskNotifyGiveFromISR( g_handler_task, &woken );

        /* 千万别在这里写 BSP_LOG()：串口发送很慢，会拖死整个系统 */
    }

    return woken;    /* BSP 会据此决定要不要立刻切换任务 */
}

void HandlerTask( void * arg )
{
    uint32_t i = 0U;

    ( void ) arg;

    BSP_LOG( "HANDLER", "started (highest priority), waiting for notifications" );

    for( ;; )
    {
        /* ulTaskNotifyTake(pdTRUE, portMAX_DELAY)
         *   pdTRUE          = 取到通知后把计数清零（当二值信号量用）
         *   portMAX_DELAY   = 没通知就一直阻塞，一点 CPU 都不占 */
        ( void ) ulTaskNotifyTake( pdTRUE, portMAX_DELAY );

        i++;

        /* ISR 已经结束，这里可以放心地打印、做耗时计算 */
        BSP_LOG( "HANDLER", "deferred job #%lu done, irq_count=%lu",
                 ( unsigned long ) i,
                 ( unsigned long ) g_irq_count );
    }
}

void ReporterTask( void * arg )
{
    uint32_t snapshot;

    ( void ) arg;

    for( ;; )
    {
        /* 临界区：读取 32 位共享变量时暂时关中断，保证读到的是“同一时刻”的值。
         * 临界区必须尽量短，且里面绝对不能调用会阻塞的 API。 */
        taskENTER_CRITICAL();
        snapshot = g_irq_count;
        taskEXIT_CRITICAL();

        BSP_LOG( "REPORT", "1 second passed: %lu IRQs, %lu notifications sent",
                 ( unsigned long ) snapshot,
                 ( unsigned long ) g_notify_count );

        vTaskDelay( pdMS_TO_TICKS( REPORTER_TASK_PERIOD_MS ) );
    }
}
