/*
 * app_start.c —— 创建两个信号量和三个任务
 */

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

#include "app_config.h"
#include "app_start.h"
#include "app_tasks.h"
#include "bsp_debug.h"
#include "bsp_irq_timer.h"
#include "bsp_key.h"

SemaphoreHandle_t g_key_semaphore   = NULL;
SemaphoreHandle_t g_token_semaphore = NULL;

void app_start( void )
{
    BaseType_t ret;

    bsp_debug_init();
    bsp_key_init();

    /* 二值信号量创建后计数为 0（相当于“没有事件”），第一次 take 会阻塞 */
    g_key_semaphore = xSemaphoreCreateBinary();
    configASSERT( g_key_semaphore != NULL );

    /* 计数信号量：最多攒 5 个“令牌”，初始 0 个 */
    g_token_semaphore = xSemaphoreCreateCounting( COUNTING_SEM_MAX, COUNTING_SEM_INIT );
    configASSERT( g_token_semaphore != NULL );

    ret = xTaskCreate( WorkerTask, WORKER_TASK_NAME, WORKER_TASK_STACK_SIZE,
                       NULL, WORKER_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );

    ret = xTaskCreate( ProducerTask, PRODUCER_TASK_NAME, PRODUCER_TASK_STACK_SIZE,
                       NULL, PRODUCER_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );

    ret = xTaskCreate( ConsumerTask, CONSUMER_TASK_NAME, CONSUMER_TASK_STACK_SIZE,
                       NULL, CONSUMER_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );

    /* 用周期扫描中断模拟“按键外部中断(EXTI)”；STM32 上直接换成 EXTI 回调即可 */
    bsp_irq_timer_start( KEY_SCAN_FREQ_HZ, app_key_scan_isr );

    BSP_LOG( "APP", "binary semaphore (key events) + counting semaphore (tokens) ready" );
}
