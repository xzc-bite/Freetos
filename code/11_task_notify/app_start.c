/*
 * app_start.c —— 创建三个任务，再打开 100Hz 模拟中断
 */

#include "FreeRTOS.h"
#include "task.h"

#include "app_config.h"
#include "app_start.h"
#include "app_tasks.h"
#include "bsp_debug.h"
#include "bsp_irq_timer.h"

TaskHandle_t g_worker_task  = NULL;
TaskHandle_t g_counter_task = NULL;

void app_start( void )
{
    BaseType_t ret;

    bsp_debug_init();

    ret = xTaskCreate( WorkerTask, WORKER_TASK_NAME, WORKER_TASK_STACK_SIZE,
                       NULL, WORKER_TASK_PRIORITY, &g_worker_task );
    configASSERT( ret == pdPASS );

    ret = xTaskCreate( CounterTask, COUNTER_TASK_NAME, COUNTER_TASK_STACK_SIZE,
                       NULL, COUNTER_TASK_PRIORITY, &g_counter_task );
    configASSERT( ret == pdPASS );

    ret = xTaskCreate( ProducerTask, PRODUCER_TASK_NAME, PRODUCER_TASK_STACK_SIZE,
                       NULL, PRODUCER_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );

    bsp_irq_timer_start( IRQ_FREQ_HZ, app_irq_isr );

    BSP_LOG( "APP", "task notifications need NO extra RAM (no queue, no semaphore)" );
}
