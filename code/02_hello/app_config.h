/*
 * app_config.h —— 本实验的所有可调参数
 * ---------------------------------------------------------------------------
 * 把“参数”和“逻辑”分开写，是工程上的好习惯：
 * 想改任务优先级、周期、栈大小时，只改这一个文件就够了。
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "FreeRTOS.h"
#include "task.h"

/*------------------------------ LED 任务 ------------------------------*/
#define LED_TASK_NAME          "led"       /* 任务名，vTaskList() 里会显示（最长 16 字符） */
#define LED_TASK_PRIORITY      ( tskIDLE_PRIORITY + 1 )  /* 优先级 1：比空闲任务高一级 */
#define LED_TASK_STACK_SIZE    ( configMINIMAL_STACK_SIZE ) /* 栈大小：单位是“字”，STM32 上 1 字 = 4 字节 */
#define LED_TASK_PERIOD_MS     500U        /* LED 翻转周期（毫秒） */

/*------------------------------ Hello 任务 ----------------------------*/
#define HELLO_TASK_NAME        "hello"
#define HELLO_TASK_PRIORITY    ( tskIDLE_PRIORITY + 2 )  /* 优先级 2：比 LED 任务高一级 */
#define HELLO_TASK_STACK_SIZE  ( configMINIMAL_STACK_SIZE )
#define HELLO_TASK_PERIOD_MS   1000U       /* 打印周期（毫秒） */

#endif /* APP_CONFIG_H */
