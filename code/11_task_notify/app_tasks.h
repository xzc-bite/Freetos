/*
 * app_tasks.h —— 任务声明、句柄、中断钩子
 */

#ifndef APP_TASKS_H
#define APP_TASKS_H

#include "FreeRTOS.h"
#include "task.h"

extern TaskHandle_t g_worker_task;    /* 收“命令值”的任务 */
extern TaskHandle_t g_counter_task;   /* 把通知当计数信号量用的任务 */

BaseType_t app_irq_isr( void );

void WorkerTask( void * arg );
void CounterTask( void * arg );
void ProducerTask( void * arg );

#endif /* APP_TASKS_H */
