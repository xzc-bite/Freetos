/*
 * app_tasks.c —— 阻塞式轮询 vs 忙等
 * ---------------------------------------------------------------------------
 * 本章的两个主角：
 *   PollTask      : 每 20ms 醒来读一次按键，读完立刻 vTaskDelay() 睡觉 —— 正确写法
 *   BusyTask      : 用 while 空转“等时间”，一直占着 CPU            —— 反面教材
 *   HeartbeatTask : 优先级最低，专门用来显示“忙等期间谁被饿死了”
 */

#include "FreeRTOS.h"
#include "task.h"

#include "app_config.h"
#include "app_tasks.h"
#include "bsp_debug.h"
#include "bsp_key.h"
#include "bsp_led.h"

/* 忙等：不停读 tick 计数，直到过去了 ms 毫秒。
 * 注意它和 vTaskDelay() 的本质区别：忙等时任务仍然是 Running / Ready，
 * 内核不会把 CPU 让给别人，所以低优先级任务在这段时间完全没机会运行。 */
static void prv_busy_ms( uint32_t ms )
{
    TickType_t start = xTaskGetTickCount();

    while( ( xTaskGetTickCount() - start ) < pdMS_TO_TICKS( ms ) )
    {
        /* 空转 */
    }
}

void PollTask( void * arg )
{
    uint32_t pressed_samples = 0U;   /* 连续读到“按下”的次数 */
    int      last_reported   = 0;    /* 上一次上报的状态，用来做边沿检测 */
    uint32_t press_count     = 0U;

    ( void ) arg;

    BSP_LOG( "POLL", "started: read key every %u ms, debounce=%u samples",
             ( unsigned int ) POLL_TASK_PERIOD_MS,
             ( unsigned int ) KEY_DEBOUNCE_SAMPLES );

    for( ;; )
    {
        /* 1. 读一次原始电平（BSP 不做消抖，消抖是应用层的活） */
        if( bsp_key_is_pressed() != 0 )
        {
            pressed_samples++;
        }
        else
        {
            pressed_samples = 0U;
        }

        /* 2. 连续 N 次都按下 -> 认为按键稳定了；只在“从未按下变成按下”时报一次 */
        if( ( pressed_samples >= KEY_DEBOUNCE_SAMPLES ) && ( last_reported == 0 ) )
        {
            last_reported = 1;
            press_count++;
            bsp_led_toggle();
            BSP_LOG( "POLL", "KEY PRESSED #%lu -> LED toggled", ( unsigned long ) press_count );
        }
        else if( ( pressed_samples == 0U ) && ( last_reported != 0 ) )
        {
            last_reported = 0;
            BSP_LOG( "POLL", "key released" );
        }

        /* 3. ★ 关键：干完活马上阻塞，把 CPU 让出去。
         *    vTaskDelay(0) 等价于 taskYIELD()，表示“我不睡，但请让同优先级的先跑”。 */
        vTaskDelay( pdMS_TO_TICKS( POLL_TASK_PERIOD_MS ) );
    }
}

void BusyTask( void * arg )
{
    uint32_t round = 0U;

    ( void ) arg;

    for( ;; )
    {
        vTaskDelay( pdMS_TO_TICKS( BUSY_TASK_PERIOD_MS ) );

        round++;
        BSP_LOG( "BUSY", "round %lu: busy-wait START (no blocking!)", ( unsigned long ) round );
        prv_busy_ms( BUSY_TASK_HOLD_MS );
        BSP_LOG( "BUSY", "round %lu: busy-wait END", ( unsigned long ) round );
    }
}

void HeartbeatTask( void * arg )
{
    uint32_t beat = 0U;

    ( void ) arg;

    for( ;; )
    {
        beat++;
        BSP_LOG( "BEAT", "alive #%lu (lowest priority)", ( unsigned long ) beat );

        /* 对比：如果把这一句换成 prv_busy_ms(200)，
         * 那么它自己也会变成“霸占 CPU 的任务”，其它任务就都别想跑了。 */
        vTaskDelay( pdMS_TO_TICKS( HEARTBEAT_TASK_PERIOD_MS ) );
    }
}
