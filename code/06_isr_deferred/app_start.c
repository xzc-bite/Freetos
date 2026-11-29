/*
 * app_start.c —— 创建任务并启动“硬件定时中断”
 */

#include "FreeRTOS.h"
#include "task.h"

#include "app_config.h"
#include "app_start.h"
#include "app_tasks.h"
#include "bsp_debug.h"
#include "bsp_irq_timer.h"

TaskHandle_t g_handler_task = NULL;

void app_start( void )
{
    BaseType_t ret;

    bsp_debug_init();

    ret = xTaskCreate( HandlerTask, HANDLER_TASK_NAME, HANDLER_TASK_STACK_SIZE,
                       NULL, HANDLER_TASK_PRIORITY, &g_handler_task );
    configASSERT( ret == pdPASS );

    ret = xTaskCreate( ReporterTask, REPORTER_TASK_NAME, REPORTER_TASK_STACK_SIZE,
                       NULL, REPORTER_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );

    /* 最后再打开中断源：确保任务句柄已经就绪，中断一来就能找到要通知的任务。
     * STM32 上对应 CubeMX 里使能 TIM2 中断 + HAL_TIM_Base_Start_IT()。 */
    bsp_irq_timer_start( ISR_FREQ_HZ, app_timer_isr );

    BSP_LOG( "APP", "timer IRQ at %u Hz registered; ISR only notifies, task does the work",
             ( unsigned int ) ISR_FREQ_HZ );
}
