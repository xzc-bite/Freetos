/*
 * app_tasks.h —— 任务 / 中断钩子声明与共享句柄
 */

#ifndef APP_TASKS_H
#define APP_TASKS_H

#include "FreeRTOS.h"
#include "task.h"

extern TaskHandle_t g_handler_task;   /* 中断要通知的那个任务 */

/* 运行在中断上下文：返回 pdTRUE 表示“唤醒了更高优先级任务，请立刻切换” */
BaseType_t app_timer_isr( void );

void HandlerTask( void * arg );
void ReporterTask( void * arg );

#endif /* APP_TASKS_H */
