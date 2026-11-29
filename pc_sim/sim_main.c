/*
 * sim_main.c —— PC 模拟器入口（所有示例程序共用）
 * ---------------------------------------------------------------------------
 * 它模拟了 STM32 工程 main() 的骨架：
 *
 *     STM32 (CubeMX 生成的 main.c)               PC 模拟器 (本文件)
 *     --------------------------------           ------------------------------
 *     HAL_Init / SystemClock_Config / MX_xxx_Init   sim_core_init()
 *     (外设初始化)                                   app_sim_setup()  <- 剧本
 *     app_start()      <- USER CODE 2                app_start()
 *     osKernelStart()   / vTaskStartScheduler()      vTaskStartScheduler()
 *     while (1)                                       (不会返回)
 *
 * 所以实验目录里的 app_start.c、app_tasks.c 在两个平台上是一模一样的文件。
 */

#include "FreeRTOS.h"
#include "task.h"

#include "sim_api.h"
#include "sim_core.h"

int main( void )
{
    /* 1. 控制台、高精度计数器、事件表 */
    sim_core_init();

    /* 2. 实验自己的“剧本”：第几秒按键、串口收到什么、运行多久 */
    app_sim_setup();

    /* 3. 启动模拟外设线程（时间轴线程 + 看门狗线程） */
    sim_core_start();

    /* 4. 创建任务、队列、信号量……（与 STM32 上调用的是同一个函数） */
    app_start();

    /* 5. 启动调度器：从这里开始，CPU 的使用权交给 FreeRTOS */
    ( void ) vTaskStartScheduler();

    /* 正常情况下永远运行不到这里。如果到了，多半是堆内存不够，空闲任务/定时器任务创建失败 */
    sim_print( "[SIM] ERROR: vTaskStartScheduler() returned! Check configTOTAL_HEAP_SIZE.\r\n" );
    return 1;
}
