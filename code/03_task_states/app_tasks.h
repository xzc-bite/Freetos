/*
 * app_tasks.h —— 任务函数声明 + 任务句柄
 * 句柄相当于任务的“身份证”，别的文件想挂起 / 恢复它就要靠句柄。
 */

#ifndef APP_TASKS_H
#define APP_TASKS_H

#include "FreeRTOS.h"
#include "task.h"

/* 定义在 app_start.c，别的文件用 extern 声明后就能访问 */
extern TaskHandle_t g_blink_task;
extern TaskHandle_t g_printer_task;
extern TaskHandle_t g_monitor_task;

void BlinkTask( void * arg );       /* 周期性翻 LED：大部分时间处于阻塞态 */
void PrinterTask( void * arg );     /* 连续打印几行：演示同优先级时间片 */
void MonitorTask( void * arg );     /* 读其它任务的状态，并挂起 / 恢复 printer */

#endif /* APP_TASKS_H */
