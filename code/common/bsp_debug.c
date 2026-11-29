/*
 * bsp_debug.c —— 日志输出（STM32 HAL 版本）
 * ---------------------------------------------------------------------------
 * BSP_LOG("LED", "count=%lu", n) 通过串口打印出：
 *
 *     [  1234 ms][LED     ] count=5
 *
 * 实现要点：
 *   1. 先把整行内容格式化到缓冲区，再一次性发送，保证一行内容不会被截断；
 *   2. 用一个互斥量保护串口：多个任务同时打印时，总是“谁先拿到锁谁先打完一整行”。
 *      （互斥量的原理见 docs/09 章，这里先当黑盒用即可。）
 *
 * 性能提醒：HAL_UART_Transmit() 是阻塞发送。115200 波特率下每秒钟大约能发 11520 字节，
 *           一行 40 字符的日志约耗时 3.5ms。日志不要打得太频繁，否则任务会被串口拖慢。
 */

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "main.h"            /* HAL 库头文件（CubeMX 生成） */

#include <stdarg.h>
#include <stdio.h>

#include "bsp_debug.h"
#include "bsp_board.h"

/* 单条日志的最大长度（包括时间戳和标签）。超出的部分会被截断。 */
#define BSP_LOG_BODY_SIZE       256
#define BSP_LOG_LINE_SIZE       ( BSP_LOG_BODY_SIZE + 48 )
#define BSP_LOG_TX_TIMEOUT_MS   100

static SemaphoreHandle_t g_log_mutex = NULL;

void bsp_debug_init( void )
{
    /* 调度器启动之前就可以创建互斥量 */
    if( g_log_mutex == NULL )
    {
        g_log_mutex = xSemaphoreCreateMutex();
    }
}

void bsp_log( const char * tag, const char * fmt, ... )
{
    char        body[ BSP_LOG_BODY_SIZE ];
    char        line[ BSP_LOG_LINE_SIZE ];
    va_list     ap;
    int         n;
    int         total;
    TickType_t  timeout = 0;    /* 调度器还没启动时不等待（也不能等待） */

    /* 1. 把用户的内容格式化到 body */
    va_start( ap, fmt );
    n = vsnprintf( body, sizeof( body ), fmt, ap );
    va_end( ap );

    if( n < 0 )
    {
        return;
    }
    if( n >= ( int ) sizeof( body ) )
    {
        n = ( int ) sizeof( body ) - 1;
    }

    /* 2. 加上时间戳（tick 数，1 tick = 1ms）和标签，拼成完整的一行 */
    total = snprintf( line, sizeof( line ), "[%6lu ms][%-8s] %s\r\n",
                      ( unsigned long ) xTaskGetTickCount(),
                      tag,
                      body );

    if( ( total <= 0 ) || ( total >= ( int ) sizeof( line ) ) )
    {
        return;
    }

    /* 3. 拿到互斥量再发送。调度器运行起来之后，如果别的任务正在打印，最多等 100ms */
#if ( INCLUDE_xTaskGetSchedulerState == 1 )
    if( xTaskGetSchedulerState() == taskSCHEDULER_RUNNING )
    {
        timeout = pdMS_TO_TICKS( BSP_LOG_TX_TIMEOUT_MS );
    }
#endif

    if( ( g_log_mutex != NULL ) && ( xSemaphoreTake( g_log_mutex, timeout ) == pdTRUE ) )
    {
        ( void ) HAL_UART_Transmit( &BSP_UART_HANDLE, ( uint8_t * ) line, ( uint16_t ) total, BSP_LOG_TX_TIMEOUT_MS );
        ( void ) xSemaphoreGive( g_log_mutex );
    }
}
