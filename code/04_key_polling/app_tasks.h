/*
 * app_tasks.h —— 任务函数声明
 */

#ifndef APP_TASKS_H
#define APP_TASKS_H

void PollTask( void * arg );        /* 20ms 周期轮询按键并消抖 */
void BusyTask( void * arg );        /* 反面教材：用 while 空转代替延时 */
void HeartbeatTask( void * arg );   /* 低优先级心跳，用来观察 CPU 被霸占 */

#endif /* APP_TASKS_H */
