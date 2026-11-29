/*
 * app_start.c —— 创建两个事件组和所有任务
 */

#include "FreeRTOS.h"
#include "task.h"
#include "event_groups.h"

#include "app_config.h"
#include "app_start.h"
#include "app_tasks.h"
#include "bsp_debug.h"

EventGroupHandle_t g_boot_events = NULL;
EventGroupHandle_t g_sync_events = NULL;

void app_start( void )
{
    BaseType_t ret;

    bsp_debug_init();

    g_boot_events = xEventGroupCreate();
    configASSERT( g_boot_events != NULL );
    g_sync_events = xEventGroupCreate();
    configASSERT( g_sync_events != NULL );

    /* 1. 开机自检：三个模块各自延时后置位 */
    ret = xTaskCreate( InitTask, "init_sensor", TASK_STACK_SIZE,
                       ( void * ) BIT_SENSOR_READY, INIT_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );
    ret = xTaskCreate( InitTask, "init_motor", TASK_STACK_SIZE,
                       ( void * ) BIT_MOTOR_READY, INIT_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );
    ret = xTaskCreate( InitTask, "init_comm", TASK_STACK_SIZE,
                       ( void * ) BIT_COMM_READY, INIT_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );

    /* 2. 等待“全部就绪”的协调任务 */
    ret = xTaskCreate( CoordinatorTask, "coordinator", TASK_STACK_SIZE,
                       NULL, COORD_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );

    /* 3. 等待“任意一个报警”的任务 + 触发报警的任务 */
    ret = xTaskCreate( AlarmTask, "alarm", TASK_STACK_SIZE,
                       NULL, ALARM_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );
    ret = xTaskCreate( AlarmInjectorTask, "injector", TASK_STACK_SIZE,
                       NULL, INIT_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );

    /* 4. 集合点：三个任务必须都到达，才一起往下走 */
    ret = xTaskCreate( SyncTask, "sync_A", TASK_STACK_SIZE,
                       ( void * ) BIT_SYNC_A, SYNC_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );
    ret = xTaskCreate( SyncTask, "sync_B", TASK_STACK_SIZE,
                       ( void * ) BIT_SYNC_B, SYNC_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );
    ret = xTaskCreate( SyncTask, "sync_C", TASK_STACK_SIZE,
                       ( void * ) BIT_SYNC_C, SYNC_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );

    BSP_LOG( "APP", "2 event groups created; 9 tasks running" );
}
