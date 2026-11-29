/*
 * app_tasks.h —— 内存实验任务声明
 */

#ifndef APP_TASKS_H
#define APP_TASKS_H

void MemTask( void * arg );          /* 依次演示各种创建方式 */
void StaticTask( void * arg );       /* 用静态内存创建的任务 */

#endif /* APP_TASKS_H */
