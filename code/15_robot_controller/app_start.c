/*
 * app_start.c —— 组装整台“小车”：先造通信对象，再建任务，最后开中断
 * ---------------------------------------------------------------------------
 * ★ 创建顺序是通用套路，背下来：
 *     1. 队列 / 互斥量 / 事件组 / 定时器
 *     2. 任务
 *     3. 外设中断
 *   反过来会让中断在对象还没建好时就闯进来。
 */

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "event_groups.h"
#include "timers.h"

#include "app_config.h"
#include "app_start.h"
#include "app_tasks.h"
#include "bsp_debug.h"
#include "bsp_irq_timer.h"
#include "bsp_led.h"

QueueHandle_t      g_sensor_queue   = NULL;
QueueHandle_t      g_cmd_queue      = NULL;
SemaphoreHandle_t  g_state_mutex    = NULL;
EventGroupHandle_t g_events         = NULL;
TimerHandle_t      g_watchdog_timer = NULL;
TaskHandle_t       g_sensor_task    = NULL;
robot_state_t      g_state          = { 0U, 0U };

static void prv_watchdog_cb( TimerHandle_t timer )
{
    ( void ) timer;
    BSP_LOG( "WATCHDOG", "*** control loop stalled for %u ms! ***",
             ( unsigned int ) WATCHDOG_MS );
}

void app_start( void )
{
    BaseType_t ret;

    bsp_debug_init();
    bsp_led_init();

    /* 1. 通信与同步对象 */
    g_sensor_queue = xQueueCreate( SENSOR_QUEUE_LENGTH, sizeof( sensor_msg_t ) );
    g_cmd_queue    = xQueueCreate( CMD_QUEUE_LENGTH, sizeof( motor_cmd_t ) );
    g_state_mutex  = xSemaphoreCreateMutex();
    g_events       = xEventGroupCreate();
    configASSERT( ( g_sensor_queue != NULL ) && ( g_cmd_queue != NULL ) &&
                  ( g_state_mutex != NULL ) && ( g_events != NULL ) );

    g_watchdog_timer = xTimerCreate( "ctrl_watchdog", pdMS_TO_TICKS( WATCHDOG_MS ),
                                     pdFALSE, NULL, prv_watchdog_cb );
    configASSERT( g_watchdog_timer != NULL );
    configASSERT( xTimerStart( g_watchdog_timer, 0U ) == pdPASS );

    /* 2. 六个任务，组成一个 采样 -> 融合 -> 决策 -> 执行 的流水线 */
    ret = xTaskCreate( SensorTask, "sensor", TASK_STACK_SIZE,
                       NULL, SENSOR_TASK_PRIORITY, &g_sensor_task );
    configASSERT( ret == pdPASS );
    ret = xTaskCreate( FusionTask, "fusion", TASK_STACK_SIZE,
                       NULL, FUSION_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );
    ret = xTaskCreate( DecisionTask, "decision", TASK_STACK_SIZE,
                       NULL, DECISION_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );
    ret = xTaskCreate( MotorTask, "motor", TASK_STACK_SIZE,
                       NULL, MOTOR_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );
    ret = xTaskCreate( CommTask, "comm", TASK_STACK_SIZE,
                       NULL, COMM_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );
    ret = xTaskCreate( LogTask, "log", TASK_STACK_SIZE,
                       NULL, LOG_TASK_PRIORITY, NULL );
    configASSERT( ret == pdPASS );

    /* 3. 打开采样中断 */
    bsp_irq_timer_start( SENSOR_FREQ_HZ, app_sensor_isr );

    BSP_LOG( "APP", "robot pipeline ready: ISR -> sensor -> fusion -> decision -> motor" );
}
