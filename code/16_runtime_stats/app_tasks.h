/*
 * app_tasks.h —— 任务声明与空闲钩子
 */

#ifndef APP_TASKS_H
#define APP_TASKS_H

/* 空闲任务每循环一次就调用一次，用来估算 CPU 空闲比例（在 app_sim.c 里注册） */
void app_idle_hook( void );

void StatsTask( void * arg );
void BusyTask( void * arg );
void WorkerTask( void * arg );

#endif /* APP_TASKS_H */
