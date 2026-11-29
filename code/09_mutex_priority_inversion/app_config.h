/*
 * app_config.h —— 互斥量与优先级反转实验参数
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "FreeRTOS.h"
#include "task.h"

/* 三个角色的优先级：低 < 中 < 高。数字越大越优先 */
#define LOW_TASK_PRIORITY         ( tskIDLE_PRIORITY + 1 )
#define MID_TASK_PRIORITY         ( tskIDLE_PRIORITY + 3 )
#define HIGH_TASK_PRIORITY        ( tskIDLE_PRIORITY + 5 )
#define DIRECTOR_TASK_PRIORITY    ( tskIDLE_PRIORITY + 6 )

#define WORKER_STACK_SIZE         ( configMINIMAL_STACK_SIZE )

/* 各角色开始行动的时刻（相对每一轮开始） */
#define LOW_START_MS              100U
#define HIGH_START_MS             200U
#define MID_START_MS              250U

#define LOW_HOLD_MS               400U   /* 低优先级任务占用共享资源多久 */
#define MID_BUSY_MS               500U   /* 中优先级任务空转多久 */
#define ROUND_GAP_MS              2000U  /* 两轮之间留出的观察时间 */

#endif /* APP_CONFIG_H */
