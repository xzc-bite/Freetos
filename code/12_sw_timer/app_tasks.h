/*
 * app_tasks.h —— 喂狗任务声明与定时器句柄
 */

#ifndef APP_TASKS_H
#define APP_TASKS_H

#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"

extern TimerHandle_t g_watchdog_timer;   /* 一次性“看门狗”，需要不断重置 */

void FeederTask( void * arg );

#endif /* APP_TASKS_H */
