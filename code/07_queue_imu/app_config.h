/*
 * app_config.h —— 队列实验参数（模拟 IMU 传感器采样）
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "FreeRTOS.h"
#include "task.h"

#define SAMPLE_FREQ_HZ            100U   /* 采样中断 100Hz：每 10ms 产生一个数据 */
#define QUEUE_LENGTH              8U     /* 队列最多缓存 8 个样本 */
#define REPORT_EVERY              20U    /* 每处理 20 个样本打印一次统计 */

#define PROCESS_TASK_NAME         "process"
#define PROCESS_TASK_PRIORITY     ( tskIDLE_PRIORITY + 3 )
#define PROCESS_TASK_STACK_SIZE   ( configMINIMAL_STACK_SIZE )
#define PROCESS_WAIT_MS           100U   /* 队列空时最多等 100ms */

#define HOG_TASK_NAME             "hog"
#define HOG_TASK_PRIORITY         ( tskIDLE_PRIORITY + 4 )  /* 故意比 process 高 */
#define HOG_TASK_STACK_SIZE       ( configMINIMAL_STACK_SIZE )
#define HOG_TASK_AT_MS            2000U  /* 第 2 秒开始霸占 CPU */
#define HOG_TASK_HOLD_MS          300U   /* 霸占 300ms，队列一定会被填满 */

#endif /* APP_CONFIG_H */
