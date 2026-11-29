/*
 * app_tasks.h —— 任务 / 中断钩子声明、共享对象
 */

#ifndef APP_TASKS_H
#define APP_TASKS_H

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include <stdint.h>

/* 一条传感器数据。队列按值拷贝，所以结构体里不要放“会失效的指针”。 */
typedef struct
{
    TickType_t tick;      /* 采样时刻 */
    uint16_t   value;     /* 模拟的 AD 值 */
} sensor_sample_t;

extern QueueHandle_t g_sensor_queue;

BaseType_t app_sample_isr( void );   /* 100Hz 采样中断 */

void ProcessTask( void * arg );      /* 消费者 */
void HogTask( void * arg );          /* 制造队列溢出 */

#endif /* APP_TASKS_H */
