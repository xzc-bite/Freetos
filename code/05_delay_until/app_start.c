/*
 * app_start.c —— 创建两个“周期任务”
 */

#include "FreeRTOS.h"
#include "task.h"

#include "app_config.h"
#include "app_start.h"
#include "app_tasks.h"
#include "bsp_debug.h"

void app_start( void )
{
    BaseType_t ret;

    bsp_debug_init();

    ret = xTaskCreate( DriftTask, DRIFT_TASK_NAME, DRIFT_TASK_STACK_SIZE,
                       NULL, DRIFT_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );

    ret = xTaskCreate( ExactTask, EXACT_TASK_NAME, EXACT_TASK_STACK_SIZE,
                       NULL, EXACT_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );

    BSP_LOG( "APP", "target period=%u ms, workload=%u ms, %u cycles",
             ( unsigned int ) PERIOD_MS, ( unsigned int ) WORKLOAD_MS,
             ( unsigned int ) TOTAL_CYCLES );
}
