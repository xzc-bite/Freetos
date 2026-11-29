/*
 * app_config.h —— 内存管理实验参数
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "FreeRTOS.h"
#include "task.h"

#define MEM_TASK_PRIORITY         ( tskIDLE_PRIORITY + 3 )
#define MEM_TASK_STACK_SIZE       ( configMINIMAL_STACK_SIZE )
#define STEP_GAP_MS               400U   /* 每一步之间停一下，方便对照日志 */

#define STATIC_TASK_STACK_WORDS   256U   /* 静态任务栈：单位是“字”，不是字节 */
#define DYNAMIC_TASK_STACK_WORDS  ( configMINIMAL_STACK_SIZE )

#endif /* APP_CONFIG_H */
