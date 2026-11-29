/*
 * app_start.c —— 创建三个任务
 */

#include "FreeRTOS.h"
#include "task.h"

#include "app_config.h"
#include "app_start.h"
#include "app_tasks.h"
#include "bsp_debug.h"
#include "bsp_key.h"
#include "bsp_led.h"

void app_start( void )
{
    BaseType_t ret;

    bsp_debug_init();
    bsp_key_init();
    bsp_led_init();

    ret = xTaskCreate( PollTask, POLL_TASK_NAME, POLL_TASK_STACK_SIZE,
                       NULL, POLL_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );

    ret = xTaskCreate( BusyTask, BUSY_TASK_NAME, BUSY_TASK_STACK_SIZE,
                       NULL, BUSY_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );

    ret = xTaskCreate( HeartbeatTask, HEARTBEAT_TASK_NAME, HEARTBEAT_TASK_STACK_SIZE,
                       NULL, HEARTBEAT_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );

    BSP_LOG( "APP", "3 tasks created; key presses are scripted by app_sim.c" );
}
