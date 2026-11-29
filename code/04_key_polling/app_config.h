/*
 * app_config.h —— 按键轮询实验的可调参数
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "FreeRTOS.h"
#include "task.h"

/* 轮询周期 20ms：按键消抖的经典采样间隔 */
#define POLL_TASK_NAME           "poll"
#define POLL_TASK_PRIORITY       ( tskIDLE_PRIORITY + 3 )
#define POLL_TASK_STACK_SIZE     ( configMINIMAL_STACK_SIZE )
#define POLL_TASK_PERIOD_MS      20U

/* 连续采样到这么多次“按下”才认为是一次有效按键（简单消抖） */
#define KEY_DEBOUNCE_SAMPLES     3U

/* 故意写一个“忙等”任务，用来演示它如何把低优先级任务饿死 */
#define BUSY_TASK_NAME           "busy"
#define BUSY_TASK_PRIORITY       ( tskIDLE_PRIORITY + 3 )
#define BUSY_TASK_STACK_SIZE     ( configMINIMAL_STACK_SIZE )
#define BUSY_TASK_PERIOD_MS      1500U
#define BUSY_TASK_HOLD_MS        250U  /* 故意跨过好几个 BEAT 的唤醒点，饿死效果才看得见 */

/* 低优先级的“心跳”任务：忙等期间它会消失 */
#define HEARTBEAT_TASK_NAME      "heartbeat"
#define HEARTBEAT_TASK_PRIORITY  ( tskIDLE_PRIORITY + 1 )
#define HEARTBEAT_TASK_STACK_SIZE ( configMINIMAL_STACK_SIZE )
#define HEARTBEAT_TASK_PERIOD_MS 200U

#endif /* APP_CONFIG_H */
