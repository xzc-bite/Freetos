/*
 * app_tasks.h —— 任务 / 中断钩子声明与信号量句柄
 */

#ifndef APP_TASKS_H
#define APP_TASKS_H

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

/* 二值信号量：把“按键按下”这个事件从中断带给任务 */
extern SemaphoreHandle_t g_key_semaphore;
/* 计数信号量：可以累积多个事件 */
extern SemaphoreHandle_t g_token_semaphore;

BaseType_t app_key_scan_isr( void );

void WorkerTask( void * arg );
void ProducerTask( void * arg );
void ConsumerTask( void * arg );

#endif /* APP_TASKS_H */
