/*
 * app_config.h —— 周期控制实验参数
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "FreeRTOS.h"
#include "task.h"

#define PERIOD_MS                100U   /* 目标周期：100ms */
#define WORKLOAD_MS              20U    /* 每个周期里“干活”要花 20ms */
#define TOTAL_CYCLES             16U    /* 一共跑多少轮，跑完打印总结 */

#define DRIFT_TASK_NAME          "drift"
#define DRIFT_TASK_PRIORITY      ( tskIDLE_PRIORITY + 3 )
#define DRIFT_TASK_STACK_SIZE    ( configMINIMAL_STACK_SIZE )

#define EXACT_TASK_NAME          "exact"
#define EXACT_TASK_PRIORITY      ( tskIDLE_PRIORITY + 3 )
#define EXACT_TASK_STACK_SIZE    ( configMINIMAL_STACK_SIZE )

#endif /* APP_CONFIG_H */
