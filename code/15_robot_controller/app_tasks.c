/*
 * app_tasks.c —— 综合项目：把前面所有知识点串成一条机器人流水线
 * ---------------------------------------------------------------------------
 *
 *   [50Hz 定时中断]
 *        | vTaskNotifyGiveFromISR()            <- 任务通知（第 11 章）
 *        v
 *   SensorTask  读传感器 -> xQueueSend()      <- 队列（第 07 章）
 *        |
 *        v
 *   FusionTask  滑动平均 -> mutex 保护共享状态 <- 互斥量（第 09 章）
 *        |            +---> xEventGroupSetBits()   <- 事件组（第 10 章）
 *        v
 *   DecisionTask 等 READY_BITS -> 算控制量 -> xQueueSend()
 *        |            +---> xTimerReset() 喂看门狗  <- 软件定时器（第 12 章）
 *        v
 *   MotorTask   执行（LED / 电机）
 *
 *   CommTask 负责上报“通信就绪”，中途故意断开一次，制造看门狗报警；
 *   LogTask  低优先级，周期性打印系统状态。
 *
 * 关键设计：中断里只发一个通知，所有耗时工作都在任务里做（第 06 章）。
 */

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "event_groups.h"
#include "timers.h"

#include <stdint.h>

#include "app_config.h"
#include "app_tasks.h"
#include "bsp_debug.h"
#include "bsp_led.h"

static volatile uint32_t g_sample_no = 0U;

BaseType_t app_sensor_isr( void )
{
    BaseType_t woken = pdFALSE;

    g_sample_no++;
    /* 中断里绝不读传感器、绝不打印，只把“该采样了”这件事告诉任务 */
    vTaskNotifyGiveFromISR( g_sensor_task, &woken );
    return woken;
}

void SensorTask( void * arg )
{
    sensor_msg_t msg;
    uint32_t     n = 0U;

    ( void ) arg;

    for( ;; )
    {
        /* 没通知就阻塞，一点 CPU 都不占 */
        ( void ) ulTaskNotifyTake( pdTRUE, portMAX_DELAY );

        n++;
        msg.tick = xTaskGetTickCount();

        /* 模拟一个来回摆动的超声波测距值：900 -> 100 -> 900 ... */
        msg.distance_mm = ( uint16_t ) ( 100U + ( ( n * 37U ) % 800U ) );

        /* 队列满就直接丢掉这一帧，不让传感器任务被拖住 */
        ( void ) xQueueSend( g_sensor_queue, &msg, 0U );
    }
}

void FusionTask( void * arg )
{
    sensor_msg_t msg;
    uint32_t     window[ FILTER_WINDOW ] = { 0U };
    uint32_t     idx    = 0U;
    uint32_t     sum    = 0U;
    uint32_t     i;
    uint32_t     count  = 0U;
    uint16_t     avg;

    /* 先把窗口填成一个合理初值，避免刚开机时平均值趴在 0 附近 */
    for( i = 0U; i < FILTER_WINDOW; i++ )
    {
        window[ i ] = 500U;
        sum += 500U;
    }

    ( void ) arg;

    for( ;; )
    {
        if( xQueueReceive( g_sensor_queue, &msg, portMAX_DELAY ) != pdTRUE )
        {
            continue;
        }

        /* 滑动平均：减去最旧的一帧，加上最新的一帧 */
        sum = sum - window[ idx ] + msg.distance_mm;
        window[ idx ] = msg.distance_mm;
        idx = ( idx + 1U ) % FILTER_WINDOW;
        avg = ( uint16_t ) ( sum / FILTER_WINDOW );

        /* 共享状态用互斥量保护（这里临界区很短，用临界区也行） */
        if( xSemaphoreTake( g_state_mutex, pdMS_TO_TICKS( 10U ) ) == pdTRUE )
        {
            g_state.distance_mm = avg;
            ( void ) xSemaphoreGive( g_state_mutex );
        }

        ( void ) xEventGroupSetBits( g_events, BIT_STATE_READY );

        count++;
        if( ( count % 20U ) == 0U )
        {
            BSP_LOG( "FUSION", "%lu samples, avg distance=%u mm",
                     ( unsigned long ) count, ( unsigned int ) avg );
        }
    }
}

void DecisionTask( void * arg )
{
    EventBits_t  bits;
    motor_cmd_t  cmd;
    uint16_t     distance;
    uint32_t     decisions = 0U;

    ( void ) arg;

    for( ;; )
    {
        /* 两个就绪位都亮了才做决策；超时 0 = 只看一眼，不阻塞 */
        bits = xEventGroupWaitBits( g_events, READY_BITS,
                                    pdFALSE, pdTRUE, 0U );

        if( ( bits & READY_BITS ) == READY_BITS )
        {
            if( xSemaphoreTake( g_state_mutex, pdMS_TO_TICKS( 10U ) ) == pdTRUE )
            {
                distance = g_state.distance_mm;
                ( void ) xSemaphoreGive( g_state_mutex );
            }
            else
            {
                distance = 999U;
            }

            /* 最简单的避障规则：太近就停车，否则前进 */
            if( distance < OBSTACLE_MM )
            {
                cmd.left  = 0;
                cmd.right = 0;
            }
            else
            {
                cmd.left  = 60;
                cmd.right = 60;
            }

            ( void ) xQueueSend( g_cmd_queue, &cmd, 0U );
            ( void ) xTimerReset( g_watchdog_timer, 0U );   /* 喂狗 */

            decisions++;
            if( ( decisions % 10U ) == 0U )
            {
                BSP_LOG( "DECISION", "#%lu dist=%u mm -> cmd=(%d,%d)",
                         ( unsigned long ) decisions,
                         ( unsigned int ) distance,
                         ( int ) cmd.left, ( int ) cmd.right );
            }
        }
        else
        {
            /* 条件没齐就不喂狗，看门狗会超时报警 */
            BSP_LOG( "DECISION", "not ready yet (bits=0x%02lx), skip this cycle",
                     ( unsigned long ) bits );
        }

        vTaskDelay( pdMS_TO_TICKS( CONTROL_PERIOD_MS ) );
    }
}

void MotorTask( void * arg )
{
    motor_cmd_t cmd;
    uint32_t    applied = 0U;

    ( void ) arg;

    for( ;; )
    {
        if( xQueueReceive( g_cmd_queue, &cmd, portMAX_DELAY ) == pdTRUE )
        {
            /* 真实项目里这里是 PWM 输出；模拟器里用 LED 表示“前进 / 停车” */
            if( ( cmd.left != 0 ) || ( cmd.right != 0 ) )
            {
                bsp_led_on();
            }
            else
            {
                bsp_led_off();
            }

            applied++;
            if( ( applied % 10U ) == 0U )
            {
                BSP_LOG( "MOTOR", "%lu commands applied, L=%d R=%d",
                         ( unsigned long ) applied,
                         ( int ) cmd.left, ( int ) cmd.right );
            }
        }
    }
}

void CommTask( void * arg )
{
    uint32_t elapsed;
    int      dropped = 0;

    ( void ) arg;

    /* 比看门狗超时(WATCHDOG_MS)更早建链，避免开机时出现一次无意义的误报 */
    vTaskDelay( pdMS_TO_TICKS( 100U ) );
    ( void ) xEventGroupSetBits( g_events, BIT_COMM_READY );
    BSP_LOG( "COMM", "uplink established (COMM_READY set)" );

    for( ;; )
    {
        elapsed = ( uint32_t ) xTaskGetTickCount();

        if( ( elapsed >= COMM_DROP_AT_MS ) && ( elapsed < COMM_RESUME_AT_MS ) )
        {
            if( dropped == 0 )
            {
                dropped = 1;
                ( void ) xEventGroupClearBits( g_events, BIT_COMM_READY );
                BSP_LOG( "COMM", "uplink LOST (bit cleared) -> decision will stall" );
            }
        }
        else if( dropped != 0 )
        {
            dropped = 0;
            ( void ) xEventGroupSetBits( g_events, BIT_COMM_READY );
            BSP_LOG( "COMM", "uplink RESTORED" );
        }

        vTaskDelay( pdMS_TO_TICKS( 100U ) );
    }
}

void LogTask( void * arg )
{
    uint16_t distance;
    uint8_t  mode;

    ( void ) arg;

    for( ;; )
    {
        if( xSemaphoreTake( g_state_mutex, pdMS_TO_TICKS( 10U ) ) == pdTRUE )
        {
            distance = g_state.distance_mm;
            mode     = g_state.mode;
            ( void ) xSemaphoreGive( g_state_mutex );
        }
        else
        {
            distance = 0U;
            mode     = 0U;
        }

        BSP_LOG( "LOG", "dist=%u mm mode=%u | sensorQ=%u cmdQ=%u | heap=%u B",
                 ( unsigned int ) distance,
                 ( unsigned int ) mode,
                 ( unsigned int ) uxQueueMessagesWaiting( g_sensor_queue ),
                 ( unsigned int ) uxQueueMessagesWaiting( g_cmd_queue ),
                 ( unsigned int ) xPortGetFreeHeapSize() );

        vTaskDelay( pdMS_TO_TICKS( 1000U ) );
    }
}
