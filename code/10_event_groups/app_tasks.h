/*
 * app_tasks.h —— 任务声明与事件组句柄
 */

#ifndef APP_TASKS_H
#define APP_TASKS_H

#include "FreeRTOS.h"
#include "task.h"
#include "event_groups.h"

extern EventGroupHandle_t g_boot_events;   /* 开机就绪位 + 报警位 */
extern EventGroupHandle_t g_sync_events;   /* 三个任务的集合点 */

void CoordinatorTask( void * arg );
void AlarmTask( void * arg );
void InitTask( void * arg );      /* 参数传 (void *)bit，延时后 set 一个位 */
void AlarmInjectorTask( void * arg );
void SyncTask( void * arg );      /* 参数传 (void *)bit，到集合点集合 */

#endif /* APP_TASKS_H */
