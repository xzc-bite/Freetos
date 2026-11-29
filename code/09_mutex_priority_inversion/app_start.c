/*
 * app_start.c —— 只创建一个“导演”任务，其余任务由它按需创建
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

    ret = xTaskCreate( DirectorTask, "director", configMINIMAL_STACK_SIZE,
                       NULL, DIRECTOR_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );

    BSP_LOG( "APP", "round 1 = binary semaphore (NO priority inheritance)" );
    BSP_LOG( "APP", "round 2 = mutex (WITH priority inheritance)" );
}
