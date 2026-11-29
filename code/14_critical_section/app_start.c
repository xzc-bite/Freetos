/*
 * app_start.c —— 创建共享对象和导演任务
 */

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

#include "app_config.h"
#include "app_start.h"
#include "app_tasks.h"
#include "bsp_debug.h"

volatile int          g_phase    = 1;
SemaphoreHandle_t     g_done_sem = NULL;
TaskHandle_t          g_prio_task = NULL;

void app_start( void )
{
    BaseType_t ret;

    bsp_debug_init();

    /* 计数信号量：最多 2 个 done 信号，初始 0 */
    g_done_sem = xSemaphoreCreateCounting( 2U, 0U );
    configASSERT( g_done_sem != NULL );

    ret = xTaskCreate( DirectorTask, "director", TASK_STACK_SIZE,
                       NULL, DIRECTOR_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );

    ret = xTaskCreate( PrioTask, "prio", TASK_STACK_SIZE,
                       NULL, PRIO_TASK_PRIORITY_LOW, &g_prio_task );
    configASSERT( ret == pdPASS );

    BSP_LOG( "APP", "phase 1 = no protection, 2 = critical section, 3 = suspend all" );
}
