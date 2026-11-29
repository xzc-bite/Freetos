/*
 * app_config.h —— 临界区 / 调度器锁 / 优先级调整实验参数
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "FreeRTOS.h"
#include "task.h"

#define INCREMENTS                500U   /* 每个任务自增多少次 */
#define EXPECTED                  ( 2U * INCREMENTS )

#define COUNTER_TASK_PRIORITY     ( tskIDLE_PRIORITY + 3 )
#define DIRECTOR_TASK_PRIORITY    ( tskIDLE_PRIORITY + 4 )
#define PRIO_TASK_PRIORITY_LOW    ( tskIDLE_PRIORITY + 1 )
#define PRIO_TASK_PRIORITY_HIGH   ( tskIDLE_PRIORITY + 6 )
#define TASK_STACK_SIZE           ( configMINIMAL_STACK_SIZE )

#endif /* APP_CONFIG_H */
