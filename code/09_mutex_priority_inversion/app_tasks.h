/*
 * app_tasks.h —— 任务声明与“一轮实验”的上下文
 */

#ifndef APP_TASKS_H
#define APP_TASKS_H

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

/* 三个任务共享的上下文：用哪一种锁、这一轮叫什么名字 */
typedef struct
{
    const char *        tag;
    SemaphoreHandle_t   lock;
} round_ctx_t;

void DirectorTask( void * arg );   /* 组织两轮对比实验 */

#endif /* APP_TASKS_H */
