/*
 * app_config.h —— 软件定时器实验参数
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "FreeRTOS.h"
#include "task.h"

#define ONE_SHOT_MS               1500U  /* 一次性定时器：1.5 秒后响一次 */
#define PERIODIC_MS               500U   /* 周期定时器：每 0.5 秒响一次 */
#define PERIODIC_FAST_MS          250U   /* 运行到一半后改成更快的周期 */
#define PERIODIC_STOP_AT          14U    /* 响够 14 次后自己停下 */

#define WATCHDOG_MS               600U   /* 看门狗定时器超时时间 */
#define FEED_PERIOD_MS            250U   /* 正常情况下每隔多久喂一次狗 */
#define FEED_STOP_AT_MS           4000U  /* 第 4 秒开始故意不喂狗 */
#define FEED_RESUME_AT_MS         5200U  /* 第 5.2 秒恢复喂狗 */

#define FEEDER_TASK_PRIORITY      ( tskIDLE_PRIORITY + 2 )
#define FEEDER_TASK_STACK_SIZE    ( configMINIMAL_STACK_SIZE )

#endif /* APP_CONFIG_H */
