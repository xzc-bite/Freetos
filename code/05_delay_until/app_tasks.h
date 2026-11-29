/*
 * app_tasks.h —— 任务函数声明
 */

#ifndef APP_TASKS_H
#define APP_TASKS_H

void DriftTask( void * arg );   /* 用 vTaskDelay 做周期：会漂移 */
void ExactTask( void * arg );   /* 用 vTaskDelayUntil 做周期：不漂移 */

#endif /* APP_TASKS_H */
