/*
 * app_config.h —— 综合项目参数（一台“会避障的小车”的软件骨架）
 * ---------------------------------------------------------------------------
 * 优先级按“截止期越紧、优先级越高”的原则安排（RMS 思想，见 docs/14）：
 *   Motor(执行) > Sensor(采样) > Fusion/Decision(计算) > Comm/Log(慢活)
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "FreeRTOS.h"
#include "task.h"

#define SENSOR_FREQ_HZ            50U    /* 传感器 50Hz = 每 20ms 采一次 */
#define SENSOR_QUEUE_LENGTH       8U
#define CMD_QUEUE_LENGTH          4U
#define FILTER_WINDOW             4U     /* 滑动平均窗口 */
#define CONTROL_PERIOD_MS         100U   /* 决策周期 10Hz */
#define OBSTACLE_MM               250U   /* 小于这个距离就停车 */
#define WATCHDOG_MS               500U   /* 决策停更超过 500ms 就报警 */

#define SENSOR_TASK_PRIORITY      ( tskIDLE_PRIORITY + 5 )
#define FUSION_TASK_PRIORITY      ( tskIDLE_PRIORITY + 4 )
#define DECISION_TASK_PRIORITY    ( tskIDLE_PRIORITY + 3 )
#define MOTOR_TASK_PRIORITY       ( tskIDLE_PRIORITY + 6 )
#define COMM_TASK_PRIORITY        ( tskIDLE_PRIORITY + 2 )
#define LOG_TASK_PRIORITY         ( tskIDLE_PRIORITY + 1 )

#define TASK_STACK_SIZE           ( configMINIMAL_STACK_SIZE )

#define BIT_STATE_READY           ( 1UL << 0 )
#define BIT_COMM_READY            ( 1UL << 1 )
#define READY_BITS                ( BIT_STATE_READY | BIT_COMM_READY )

#define COMM_DROP_AT_MS           5000U  /* 模拟一次通信中断 */
#define COMM_RESUME_AT_MS         6200U

#endif /* APP_CONFIG_H */
