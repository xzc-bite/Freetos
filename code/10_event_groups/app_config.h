/*
 * app_config.h —— 事件组实验参数
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "FreeRTOS.h"
#include "task.h"

#define TASK_STACK_SIZE           ( configMINIMAL_STACK_SIZE )
#define INIT_TASK_PRIORITY        ( tskIDLE_PRIORITY + 2 )
#define COORD_TASK_PRIORITY       ( tskIDLE_PRIORITY + 4 )
#define ALARM_TASK_PRIORITY       ( tskIDLE_PRIORITY + 3 )
#define SYNC_TASK_PRIORITY        ( tskIDLE_PRIORITY + 2 )

/* 开机自检的三个“就绪”位 */
#define BIT_SENSOR_READY          ( 1UL << 0 )
#define BIT_MOTOR_READY           ( 1UL << 1 )
#define BIT_COMM_READY            ( 1UL << 2 )
#define ALL_READY_BITS            ( BIT_SENSOR_READY | BIT_MOTOR_READY | BIT_COMM_READY )

/* 两个“报警”位 */
#define BIT_OVERHEAT              ( 1UL << 3 )
#define BIT_LOW_BATTERY           ( 1UL << 4 )
#define ANY_ALARM_BITS            ( BIT_OVERHEAT | BIT_LOW_BATTERY )

/* 集合点：三个任务各自的到达位 */
#define BIT_SYNC_A                ( 1UL << 0 )
#define BIT_SYNC_B                ( 1UL << 1 )
#define BIT_SYNC_C                ( 1UL << 2 )
#define ALL_SYNC_BITS             ( BIT_SYNC_A | BIT_SYNC_B | BIT_SYNC_C )

#endif /* APP_CONFIG_H */
