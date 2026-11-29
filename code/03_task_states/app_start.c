/*
 * app_start.c —— 程序入口：创建任务
 * ---------------------------------------------------------------------------
 * 调度器还没启动时调用 app_start()，所以这里只能“创建”，
 * 不能调用任何会阻塞的 API（例如 vTaskDelay、xSemaphoreTake）。
 */

#include "FreeRTOS.h"
#include "task.h"

#include "app_config.h"
#include "app_start.h"
#include "app_tasks.h"
#include "bsp_debug.h"
#include "bsp_led.h"

TaskHandle_t g_blink_task   = NULL;
TaskHandle_t g_printer_task = NULL;
TaskHandle_t g_monitor_task = NULL;

void app_start( void )
{
    BaseType_t ret;

    bsp_debug_init();
    bsp_led_init();

    /* xTaskCreate 参数：任务函数、名字、栈深(字)、传给任务的参数、优先级、回写句柄 */
    ret = xTaskCreate( BlinkTask, BLINK_TASK_NAME, BLINK_TASK_STACK_SIZE,
                       NULL, BLINK_TASK_PRIORITY, &g_blink_task );
    configASSERT( ret == pdPASS );

    ret = xTaskCreate( PrinterTask, PRINTER_TASK_NAME, PRINTER_TASK_STACK_SIZE,
                       NULL, PRINTER_TASK_PRIORITY, &g_printer_task );
    configASSERT( ret == pdPASS );

    ret = xTaskCreate( MonitorTask, MONITOR_TASK_NAME, MONITOR_TASK_STACK_SIZE,
                       NULL, MONITOR_TASK_PRIORITY, &g_monitor_task );
    configASSERT( ret == pdPASS );

    BSP_LOG( "APP", "3 tasks created (prio 2 / 2 / 4), scheduler not started yet" );
}
