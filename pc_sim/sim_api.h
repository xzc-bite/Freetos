/*
 * sim_api.h —— PC 模拟器对外提供的接口
 * ---------------------------------------------------------------------------
 * 只有两个地方会用到它：
 *   1. 每个实验目录下的 app_sim.c   —— 用来“写剧本”：第几秒按键、串口收到什么……
 *   2. pc_sim/sim_main.c            —— 模拟器入口
 * 在 STM32 工程里不会编译这个文件。
 */

#ifndef SIM_API_H
#define SIM_API_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*===========================================================================*
 * 一、每个实验必须提供的两个函数（由实验目录里的 app_start.c / app_sim.c 实现）
 *===========================================================================*/

/* 创建任务、队列、信号量等。STM32 工程里在 main.c 的 USER CODE 2 处调用它。 */
void app_start( void );

/* 只在 PC 上执行：安排模拟外设的行为，并设置模拟器运行时长。 */
void app_sim_setup( void );

/*===========================================================================*
 * 二、给模拟外设“写剧本”的函数（只能在 app_sim_setup() 里调用）
 *===========================================================================*/

/* 模拟器运行多少“模拟秒”后自动退出（0 = 一直运行，按 Ctrl+C 结束）。建议 5 ~ 15 秒。
 * 计时基准是 FreeRTOS 的 tick，和日志里 [xxxx ms] 的时间戳是同一个时钟。 */
void sim_set_run_seconds( double seconds );

/* 第 at_ms 毫秒“按下”按键，持续 hold_ms 毫秒后“松开”。可以安排多次。 */
void sim_key_press_at( uint32_t at_ms, uint32_t hold_ms );

/* 第 at_ms 毫秒时，模拟串口依次收到 data 里的 len 个字节（每个字节触发一次接收中断）。 */
void sim_uart_inject_at( uint32_t at_ms, const void * data, uint16_t len );

/* 空闲任务每循环一次就调用一次 fn（可用来估算 CPU 空闲比例，见 docs/16 章）。 */
void sim_set_idle_hook( void ( * fn )( void ) );

/*===========================================================================*
 * 三、打印（线程安全：多个任务同时打印也不会串行）
 *===========================================================================*/

/* 不带时间戳的打印。时间戳、标签请用 BSP_LOG()（见 code/common/bsp_debug.h）。 */
void sim_print( const char * fmt, ... );

/* 模拟器已经运行了多少“真实毫秒”（墙钟时间，来自高精度计数器）。
 * 如果要和日志时间戳 / vTaskDelay 对齐，请用 xTaskGetTickCount()；
 * 剧本函数 sim_key_press_at() 的 at_ms 也按模拟时间计算。 */
uint32_t sim_ms( void );

#ifdef __cplusplus
}
#endif

#endif /* SIM_API_H */
