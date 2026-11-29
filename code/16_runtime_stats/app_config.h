/*
 * app_config.h —— 调试与性能统计实验参数
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "FreeRTOS.h"
#include "task.h"

#define STATS_TASK_PRIORITY       ( tskIDLE_PRIORITY + 2 )
#define BUSY_TASK_PRIORITY        ( tskIDLE_PRIORITY + 3 )
#define WORKER_TASK_PRIORITY      ( tskIDLE_PRIORITY + 2 )
#define TASK_STACK_SIZE           ( configMINIMAL_STACK_SIZE )

#define STATS_PERIOD_MS           2000U  /* 每 2 秒打印一次统计表 */
#define BUSY_PERIOD_MS            3000U  /* 每隔 3 秒制造一次 CPU 占用 */
#define BUSY_HOLD_MS              400U
#define WORKER_PERIOD_MS          300U

#define STATS_BUFFER_SIZE         1024U  /* vTaskList 用的文本缓冲区 */

#endif /* APP_CONFIG_H */
