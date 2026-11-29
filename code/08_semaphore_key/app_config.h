/*
 * app_config.h —— 信号量实验参数
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "FreeRTOS.h"
#include "task.h"

#define KEY_SCAN_FREQ_HZ          100U   /* 100Hz 扫描按键，等价于按键外部中断 */
#define COUNTING_SEM_MAX          5U     /* 计数信号量最大计数值 */
#define COUNTING_SEM_INIT         0U     /* 初始计数 */

#define WORKER_TASK_NAME          "worker"
#define WORKER_TASK_PRIORITY      ( tskIDLE_PRIORITY + 5 )
#define WORKER_TASK_STACK_SIZE    ( configMINIMAL_STACK_SIZE )
#define WORKER_BUSY_MS            300U   /* 模拟“处理一次按键要 300ms” */

#define PRODUCER_TASK_NAME        "producer"
#define PRODUCER_TASK_PRIORITY    ( tskIDLE_PRIORITY + 2 )
#define PRODUCER_TASK_STACK_SIZE  ( configMINIMAL_STACK_SIZE )
#define PRODUCER_TASK_PERIOD_MS   200U

#define CONSUMER_TASK_NAME        "consumer"
#define CONSUMER_TASK_PRIORITY    ( tskIDLE_PRIORITY + 2 )
#define CONSUMER_TASK_STACK_SIZE  ( configMINIMAL_STACK_SIZE )
#define CONSUMER_TASK_PERIOD_MS   700U

#endif /* APP_CONFIG_H */
