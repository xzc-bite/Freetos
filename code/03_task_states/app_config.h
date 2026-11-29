/*
 * app_config.h —— 本实验的所有可调参数
 * 把“参数”和“逻辑”分开，改优先级 / 周期时只改这一个文件。
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "FreeRTOS.h"
#include "task.h"

/* 优先级数字越大越优先；0 是空闲任务，本实验最高用到 4 */
#define BLINK_TASK_NAME          "blink"
#define BLINK_TASK_PRIORITY      ( tskIDLE_PRIORITY + 2 )
#define BLINK_TASK_STACK_SIZE    ( configMINIMAL_STACK_SIZE )
#define BLINK_TASK_PERIOD_MS     500U

/* 故意和 blink 设成“同样的优先级”，用来观察时间片轮转 */
#define PRINTER_TASK_NAME        "printer"
#define PRINTER_TASK_PRIORITY    ( tskIDLE_PRIORITY + 2 )
#define PRINTER_TASK_STACK_SIZE  ( configMINIMAL_STACK_SIZE )
#define PRINTER_TASK_PERIOD_MS   700U

/* 观察员优先级最高，它一就绪就能打断上面两个任务 */
#define MONITOR_TASK_NAME        "monitor"
#define MONITOR_TASK_PRIORITY    ( tskIDLE_PRIORITY + 4 )
#define MONITOR_TASK_STACK_SIZE  ( configMINIMAL_STACK_SIZE )
#define MONITOR_TASK_PERIOD_MS   1000U

#endif /* APP_CONFIG_H */
