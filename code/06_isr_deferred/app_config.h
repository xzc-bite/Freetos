/*
 * app_config.h —— 中断延迟处理实验参数
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "FreeRTOS.h"
#include "task.h"

#define ISR_FREQ_HZ                50U    /* 模拟硬件定时器中断频率：50Hz = 20ms 一次 */
#define ISR_NOTIFY_EVERY           25U    /* 每 25 次中断(500ms)通知任务干一次活 */

#define HANDLER_TASK_NAME          "handler"
#define HANDLER_TASK_PRIORITY      ( tskIDLE_PRIORITY + 5 )  /* 高优先级：中断一通知就立刻抢到 CPU */
#define HANDLER_TASK_STACK_SIZE    ( configMINIMAL_STACK_SIZE )

#define REPORTER_TASK_NAME         "reporter"
#define REPORTER_TASK_PRIORITY     ( tskIDLE_PRIORITY + 1 )
#define REPORTER_TASK_STACK_SIZE   ( configMINIMAL_STACK_SIZE )
#define REPORTER_TASK_PERIOD_MS    1000U

#endif /* APP_CONFIG_H */
