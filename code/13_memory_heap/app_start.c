/*
 * app_start.c —— 只创建一个“内存观察员”任务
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

    ret = xTaskCreate( MemTask, "mem", MEM_TASK_STACK_SIZE,
                       NULL, MEM_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );

    BSP_LOG( "APP", "heap_4 is used by the simulator; configTOTAL_HEAP_SIZE = %u bytes",
             ( unsigned int ) configTOTAL_HEAP_SIZE );
}
