/*
 * app_tasks.c —— 两个简单的周期性任务
 * ---------------------------------------------------------------------------
 * ★ 一个任务函数的标准写法（背下来！）★
 *
 *     void XxxTask( void * arg )
 *     {
 *         TickType_t xLastWakeTime = xTaskGetTickCount();   // 1. 进入任务先做一次性的初始化
 *
 *         for( ;; )                                          // 2. 任务是一个“死循环”，永不返回
 *         {
 *             ... 干活 ...
 *             vTaskDelayUntil( &xLastWakeTime, pdMS_TO_TICKS( 100 ) );   // 3. 干完睡觉，把 CPU 让出去
 *         }
 *     }
 *
 * 三个要点：
 *   (1) 任务函数永远不 return。写任务时把它想成“一台会自己睡觉的机器”；
 *   (2) 干完活一定要调用 vTaskDelay() / vTaskDelayUntil() 或阻塞在某个事件上，
 *       否则同优先级和更低优先级的任务将永远得不到 CPU；
 *   (3) vTaskDelay(n)  =  “从现在起睡 n 个 tick”，每次唤醒时刻会往后漂移（任务本身耗时）；
 *       vTaskDelayUntil( &t, n )  =  “每隔 n 个 tick 醒来一次”，周期精确，适合做控制任务。
 *       本实验为了演示最简单的 API，使用 vTaskDelay()；第 05 章会详细比较两者。
 */

#include "FreeRTOS.h"
#include "task.h"

#include "app_config.h"
#include "app_tasks.h"
#include "bsp_led.h"
#include "bsp_debug.h"

void LedTask( void * arg )
{
    uint32_t count = 0U;

    ( void ) arg;       /* 本任务没有用到参数，加上这句避免编译器警告“参数未使用” */

    BSP_LOG( "LED", "task started, I blink the LED every %u ms", ( unsigned int ) LED_TASK_PERIOD_MS );
    bsp_led_init();

    for( ;; )
    {
        count++;
        bsp_led_toggle();

        /* BSP_LOG 的用法和 printf 一样，只是多了时间戳和标签 */
        BSP_LOG( "LED", "toggle, count=%lu", ( unsigned long ) count );

        /* pdMS_TO_TICKS( x )：把“毫秒”换算成“tick 数”。
         * configTICK_RATE_HZ = 1000 时 1 tick = 1ms，但请养成用宏的习惯，换芯片也不用改代码。 */
        vTaskDelay( pdMS_TO_TICKS( LED_TASK_PERIOD_MS ) );
    }
}

void HelloTask( void * arg )
{
    uint32_t count = 0U;

    ( void ) arg;

    /* pcTaskGetName( NULL )：NULL 表示“当前任务”，返回当前任务的名字 */
    BSP_LOG( "HELLO", "task started, my name is \"%s\", priority=%u",
             pcTaskGetName( NULL ),
             ( unsigned int ) uxTaskPriorityGet( NULL ) );

    for( ;; )
    {
        count++;
        BSP_LOG( "HELLO", "Hello FreeRTOS! count=%lu", ( unsigned long ) count );
        vTaskDelay( pdMS_TO_TICKS( HELLO_TASK_PERIOD_MS ) );
    }
}
