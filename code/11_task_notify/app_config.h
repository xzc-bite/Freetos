/*
 * app_config.h —— 任务通知实验参数
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "FreeRTOS.h"
#include "task.h"

#define IRQ_FREQ_HZ               100U  /* 100Hz 模拟中断，每 10ms 一次 */
#define IRQ_NOTIFY_EVERY          10U   /* 每 10 次中断(=100ms)发一条命令 */

#define WORKER_TASK_NAME          "worker"
#define WORKER_TASK_PRIORITY      ( tskIDLE_PRIORITY + 5 )
#define WORKER_TASK_STACK_SIZE    ( configMINIMAL_STACK_SIZE )

#define COUNTER_TASK_NAME         "counter"
#define COUNTER_TASK_PRIORITY     ( tskIDLE_PRIORITY + 2 ) /* 故意比生产者低，否则连发会被打断 */
#define COUNTER_TASK_STACK_SIZE   ( configMINIMAL_STACK_SIZE )

#define PRODUCER_TASK_NAME        "producer"
#define PRODUCER_TASK_PRIORITY    ( tskIDLE_PRIORITY + 4 ) /* 比 counter 高：连发 3 次期间不会被抢走 CPU */
#define PRODUCER_TASK_STACK_SIZE  ( configMINIMAL_STACK_SIZE )
#define PRODUCER_PERIOD_MS        1500U
#define PRODUCER_BURST            3U    /* 一次连发 3 个通知 */

#endif /* APP_CONFIG_H */
