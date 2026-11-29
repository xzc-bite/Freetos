/*
 * app_tasks.h —— 任务函数声明
 */

#ifndef APP_TASKS_H
#define APP_TASKS_H

/* LED 任务：让 LED 以固定周期闪烁 */
void LedTask( void * arg );

/* Hello 任务：周期性地打印一句话 */
void HelloTask( void * arg );

#endif /* APP_TASKS_H */
