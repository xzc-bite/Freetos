/*
 * app_start.c —— 创建三个任务，统计由 StatsTask 周期性打印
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

    ret = xTaskCreate( StatsTask, "stats", TASK_STACK_SIZE,
                       NULL, STATS_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );

    ret = xTaskCreate( BusyTask, "busy", TASK_STACK_SIZE,
                       NULL, BUSY_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );

    ret = xTaskCreate( WorkerTask, "worker", TASK_STACK_SIZE,
                       NULL, WORKER_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );

    BSP_LOG( "APP", "vTaskList / vTaskGetRunTimeStats / stack high water mark demo" );
}
