/*
 * bsp_debug.c —— 日志输出（PC 模拟器版本）
 * ---------------------------------------------------------------------------
 * BSP_LOG("LED", "count=%lu", n) 会打印出这样一行：
 *
 *     [  1234 ms][LED     ] count=5
 *       ^时间戳   ^任务/模块名  ^内容
 *
 * 时间戳是 FreeRTOS 的 tick 计数（configTICK_RATE_HZ = 1000 时，1 tick = 1ms）。
 */

#include "FreeRTOS.h"
#include "task.h"

#include <stdarg.h>
#include <stdio.h>

#include "bsp_debug.h"
#include "sim_api.h"

void bsp_debug_init( void )
{
    /* PC 上直接输出到控制台，不需要初始化 */
}

void bsp_log( const char * tag, const char * fmt, ... )
{
    char    body[ 512 ];
    va_list ap;

    /* 1. 先把用户的内容格式化到 body 里 */
    va_start( ap, fmt );
    ( void ) vsnprintf( body, sizeof( body ), fmt, ap );
    va_end( ap );

    /* 2. 再加上时间戳和标签，一次性打印整行 */
    sim_print( "[%6lu ms][%-8s] %s\r\n",
               ( unsigned long ) xTaskGetTickCount(),
               tag,
               body );
}
