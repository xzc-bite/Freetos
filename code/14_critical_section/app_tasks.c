/*
 * app_tasks.c —— 共享数据的三种保护方式 + 优先级调整
 * ---------------------------------------------------------------------------
 * g_shared++ 不是原子操作，编译后是“读 -> 加 1 -> 写回”三条指令。
 * 两个任务交叉执行时，可能都读到同一个旧值，于是加两次只生效一次（更新丢失）。
 *
 * 三种办法：
 *   1) 不保护        —— 结果小于期望值（本实验故意放大竞态，结果必错）
 *   2) 临界区        —— taskENTER_CRITICAL / taskEXIT_CRITICAL，暂时关中断
 *   3) 挂起调度器    —— vTaskSuspendAll / xTaskResumeAll，只是不切换任务，中断照常
 *
 * ★ 临界区必须“短”，里面绝对不能 vTaskDelay()、不能等队列/信号量。
 *   挂起调度器比临界区温和，适合稍长一点、但不需要中断也停下来的操作。
 */

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

#include <stdint.h>

#include "app_config.h"
#include "app_tasks.h"
#include "bsp_debug.h"

static volatile uint32_t g_shared = 0U;

static void prv_show_result( int phase, const char * method )
{
    BSP_LOG( "RESULT", "phase %d (%s): shared=%lu, expected=%lu -> %s",
             phase, method,
             ( unsigned long ) g_shared,
             ( unsigned long ) EXPECTED,
             ( g_shared == EXPECTED ) ? "OK" : "WRONG (lost updates)" );
}

void CounterTask( void * arg )
{
    uint32_t i;
    uint32_t tmp;

    ( void ) arg;

    if( g_phase == 3 )
    {
        /* 挂起调度器期间不会被别的任务抢走，但中断仍然可以发生 */
        vTaskSuspendAll();
        for( i = 0U; i < INCREMENTS; i++ )
        {
            g_shared++;
        }
        ( void ) xTaskResumeAll();
    }
    else
    {
        for( i = 0U; i < INCREMENTS; i++ )
        {
            if( g_phase == 1 )
            {
                /* 故意把竞态放大：读完立刻让出 CPU，另一个任务一定插进来 */
                tmp = g_shared;
                taskYIELD();
                g_shared = tmp + 1U;
            }
            else
            {
                /* 临界区：把一次自增保护起来，成对使用，可以嵌套 */
                taskENTER_CRITICAL();
                g_shared++;
                taskEXIT_CRITICAL();
            }
        }
    }

    ( void ) xSemaphoreGive( g_done_sem );
    vTaskDelete( NULL );
}

void PrioTask( void * arg )
{
    ( void ) arg;

    for( ;; )
    {
        BSP_LOG( "PRIO", "my current priority = %u",
                 ( unsigned int ) uxTaskPriorityGet( NULL ) );
        vTaskDelay( pdMS_TO_TICKS( 600U ) );
    }
}

void DirectorTask( void * arg )
{
    int        phase;
    uint32_t   raised = 0U;

    ( void ) arg;

    for( phase = 1; phase <= 3; phase++ )
    {
        g_phase  = phase;
        g_shared = 0U;

        /* 创建两个同优先级的计数任务 */
        configASSERT( xTaskCreate( CounterTask, "cntA", TASK_STACK_SIZE,
                                   NULL, COUNTER_TASK_PRIORITY, NULL ) == pdPASS );
        configASSERT( xTaskCreate( CounterTask, "cntB", TASK_STACK_SIZE,
                                   NULL, COUNTER_TASK_PRIORITY, NULL ) == pdPASS );

        /* 等两个任务都做完（take 两次），不能用 vTaskDelay 猜时间 */
        ( void ) xSemaphoreTake( g_done_sem, portMAX_DELAY );
        ( void ) xSemaphoreTake( g_done_sem, portMAX_DELAY );

        prv_show_result( phase,
                         ( phase == 1 ) ? "no protection" :
                         ( phase == 2 ) ? "critical section" : "suspend all" );

        /* 顺便演示优先级动态调整：第 2 阶段把 PrioTask 提权 */
        if( ( phase == 2 ) && ( raised == 0U ) )
        {
            raised = 1U;
            vTaskPrioritySet( g_prio_task, PRIO_TASK_PRIORITY_HIGH );
            BSP_LOG( "DIR", "vTaskPrioritySet(prio, %u) done",
                     ( unsigned int ) PRIO_TASK_PRIORITY_HIGH );
        }

        vTaskDelay( pdMS_TO_TICKS( 200U ) );
    }

    BSP_LOG( "DIR", "Done. Prefer a mutex (docs/09) for long shared-resource access." );

    for( ;; )
    {
        vTaskDelay( pdMS_TO_TICKS( 1000U ) );
    }
}
