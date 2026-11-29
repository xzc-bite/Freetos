/*
 * app_start.c —— 创建队列和两个任务，再打开采样中断
 */

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "app_config.h"
#include "app_start.h"
#include "app_tasks.h"
#include "bsp_debug.h"
#include "bsp_irq_timer.h"

QueueHandle_t g_sensor_queue = NULL;

void app_start( void )
{
    BaseType_t ret;

    bsp_debug_init();

    /* 先创建通信对象，再创建任务，最后打开中断 —— 这个顺序永远不会错。
     * 如果反过来，中断可能在队列还没建好时就来了。 */
    g_sensor_queue = xQueueCreate( QUEUE_LENGTH, sizeof( sensor_sample_t ) );
    configASSERT( g_sensor_queue != NULL );

    ret = xTaskCreate( ProcessTask, PROCESS_TASK_NAME, PROCESS_TASK_STACK_SIZE,
                       NULL, PROCESS_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );

    ret = xTaskCreate( HogTask, HOG_TASK_NAME, HOG_TASK_STACK_SIZE,
                       NULL, HOG_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );

    bsp_irq_timer_start( SAMPLE_FREQ_HZ, app_sample_isr );

    BSP_LOG( "APP", "queue created: %u items x %u bytes; sampling at %u Hz",
             ( unsigned int ) QUEUE_LENGTH,
             ( unsigned int ) sizeof( sensor_sample_t ),
             ( unsigned int ) SAMPLE_FREQ_HZ );
}
