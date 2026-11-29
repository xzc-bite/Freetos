/*
 * app_tasks.h —— 任务声明与共享对象
 */

#ifndef APP_TASKS_H
#define APP_TASKS_H

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

/* 当前进行到第几种保护方式：1=不保护 2=临界区 3=挂起调度器 */
extern volatile int g_phase;

/* 两个计数任务做完时各 give 一次，导演靠它“等两个工人收工” */
extern SemaphoreHandle_t g_done_sem;

/* 供优先级调整演示使用的任务句柄 */
extern TaskHandle_t g_prio_task;

void DirectorTask( void * arg );
void CounterTask( void * arg );
void PrioTask( void * arg );

#endif /* APP_TASKS_H */
