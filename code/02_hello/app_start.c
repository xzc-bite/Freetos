/*
 * app_start.c —— 程序入口：创建任务
 * ---------------------------------------------------------------------------
 * 在 STM32 上：在 main.c 的 USER CODE BEGIN 2 区域里调用 app_start();
 * 在 PC 上：   模拟器（pc_sim/sim_main.c）自动调用 app_start()。
 *
 * 注意：app_start() 运行的时候调度器还没有启动（此时我们还在 main 函数里），
 *       所以这里只做“创建”，不要在这里调用会阻塞的 API。
 */

#include "FreeRTOS.h"
#include "task.h"

#include "app_config.h"
#include "app_start.h"
#include "app_tasks.h"
#include "bsp_debug.h"
#include "bsp_led.h"

/* 任务句柄：相当于任务的“身份证”，以后要对任务做操作（挂起、恢复、删除、通知）都要用到它。
 * 如果不需要操作某个任务，创建时最后 一个参数可以传 NULL。 */
TaskHandle_t g_led_task   = NULL;
TaskHandle_t g_hello_task = NULL;

void app_start( void )
{
    BaseType_t ret;

    /* 1. 板级初始化（日志串口、LED） */
    bsp_debug_init();
    bsp_led_init();

    /* 2. 创建 LED 任务
     *    参数依次是：任务函数、任务名、栈大小（字）、任务参数、优先级、任务句柄 */
    ret = xTaskCreate( LedTask, LED_TASK_NAME, LED_TASK_STACK_SIZE, NULL, LED_TASK_PRIORITY, &g_led_task );
    configASSERT( ret == pdPASS );      /* 创建失败（通常是堆内存不够）时，停在这里 */

    /* 3. 创建 Hello 任务 */
    ret = xTaskCreate( HelloTask, HELLO_TASK_NAME, HELLO_TASK_STACK_SIZE, NULL, HELLO_TASK_PRIORITY, &g_hello_task );
    configASSERT( ret == pdPASS );

    /* 走到这里，任务只是“创建好了”，还没有开始运行。
     * 等 main() 调用 vTaskStartScheduler()（CubeMX 工程里是 osKernelStart()）之后，
     * 优先级最高的 Hello 任务会第一个跑起来。 */
    BSP_LOG( "APP", "2 tasks created, waiting for scheduler to start..." );
}
