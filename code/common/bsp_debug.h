/*
 * bsp_debug.h —— 日志接口
 * ---------------------------------------------------------------------------
 * 用法（tag 是模块/任务名，最多 8 个字符）：
 *
 *     BSP_LOG( "LED", "Hello FreeRTOS! count=%lu", ( unsigned long ) count );
 *
 * 输出（STM32 上通过串口输出，PC 模拟器上输出到控制台）：
 *
 *     [  1234 ms][LED     ] Hello FreeRTOS! count=5
 *       ^时间戳   ^标签     ^内容
 *
 * 约定：
 *   - tag 和格式串里只用英文字符，避免 Keil / 串口助手编码不一致导致乱码；
 *   - 不要在中断服务函数里调用 BSP_LOG（太慢），中断里只做“通知任务”这件事。
 */

#ifndef BSP_DEBUG_H
#define BSP_DEBUG_H

/* 串口等硬件的初始化（必须在调度器启动之前、在 app_start() 里调用一次） */
void bsp_debug_init( void );

/* 带时间戳和标签的打印。fmt 的写法与 printf 完全相同。 */
void bsp_log( const char * tag, const char * fmt, ... );

/* BSP_LOG 必须至少带一个格式串参数：BSP_LOG("LED", "hello"); */
#define BSP_LOG( tag, ... )    bsp_log( ( tag ), __VA_ARGS__ )

#endif /* BSP_DEBUG_H */
