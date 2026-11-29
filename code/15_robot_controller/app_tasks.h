/*
 * app_tasks.h —— 综合项目的数据结构、共享对象、任务声明
 */

#ifndef APP_TASKS_H
#define APP_TASKS_H

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "event_groups.h"
#include "timers.h"

/* 传感器原始读数 */
typedef struct
{
    TickType_t tick;
    uint16_t   distance_mm;
} sensor_msg_t;

/* 发给电机的控制量：左右轮速度，负数表示后退 */
typedef struct
{
    int8_t left;
    int8_t right;
} motor_cmd_t;

/* 被多个任务共享的“机器人状态”，必须用互斥量保护 */
typedef struct
{
    uint16_t distance_mm;
    uint8_t  mode;        /* 0=前进 1=停车 */
} robot_state_t;

extern QueueHandle_t      g_sensor_queue;
extern QueueHandle_t      g_cmd_queue;
extern SemaphoreHandle_t  g_state_mutex;
extern EventGroupHandle_t g_events;
extern TimerHandle_t      g_watchdog_timer;
extern TaskHandle_t       g_sensor_task;
extern robot_state_t      g_state;

BaseType_t app_sensor_isr( void );   /* 50Hz 采样中断：只发通知 */

void SensorTask( void * arg );
void FusionTask( void * arg );
void DecisionTask( void * arg );
void MotorTask( void * arg );
void CommTask( void * arg );
void LogTask( void * arg );

#endif /* APP_TASKS_H */
