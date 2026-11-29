/*
 * bsp_uart.c —— 串口驱动（STM32 HAL 版本，中断接收）
 * ---------------------------------------------------------------------------
 * 接收流程（重点！）：
 *
 *   bsp_uart_init()
 *        └─ HAL_UART_Receive_IT(&huart1, &g_rx_byte, 1)   开始接收 1 个字节
 *
 *   ……串口线上来了一个字节，硬件触发中断……
 *
 *   USART1_IRQHandler()                  <- CubeMX 生成在 stm32f4xx_it.c / stm32f1xx_it.c
 *        └─ HAL_UART_IRQHandler(&huart1)
 *              └─ HAL_UART_RxCpltCallback()              <- 本文件：每收到 1 字节调用一次
 *                    ├─ 调用应用注册的回调（在中断里！只能用 FromISR 版本的 API）
 *                    ├─ 重新开启下一字节的接收
 *                    └─ portYIELD_FROM_ISR(woken)         如果唤醒了更高优先级的任务，立即切换
 *
 * CubeMX 里需要做的事（见 docs/02 章）：
 *   - 启用 USART1（或你要用的串口），波特率 115200，开 USART1 全局中断；
 *   - 中断优先级数值必须 >= 5（例如 5），原因见 docs/06 章。
 */

#include "FreeRTOS.h"
#include "task.h"
#include "main.h"            /* HAL 库头文件（CubeMX 生成） */

#include "bsp_uart.h"
#include "bsp_board.h"

static bsp_uart_rx_cb_t g_rx_cb = NULL;    /* 应用注册的“收到 1 字节”回调 */
static uint8_t          g_rx_byte = 0;     /* HAL 接收中断使用的 1 字节缓冲区 */

void bsp_uart_init( void )
{
    /* 如果应用已经注册了回调，就立刻开始接收第 1 个字节 */
    if( g_rx_cb != NULL )
    {
        ( void ) HAL_UART_Receive_IT( &BSP_UART_HANDLE, &g_rx_byte, 1 );
    }
}

void bsp_uart_send( const uint8_t * data, uint16_t len )
{
    if( ( data != NULL ) && ( len > 0U ) )
    {
        ( void ) HAL_UART_Transmit( &BSP_UART_HANDLE, ( uint8_t * ) data, len, 1000 );
    }
}

void bsp_uart_set_rx_callback( bsp_uart_rx_cb_t cb )
{
    g_rx_cb = cb;

    /* 允许“先注册回调、后 init”，也允许“先 init、后注册回调” */
    if( cb != NULL )
    {
        ( void ) HAL_UART_Receive_IT( &BSP_UART_HANDLE, &g_rx_byte, 1 );
    }
}

/* HAL 库回调：串口“接收完成”。注意 —— 它是在中断服务函数里被调用的！ */
void HAL_UART_RxCpltCallback( UART_HandleTypeDef * huart )
{
    BaseType_t woken = pdFALSE;

    if( huart->Instance == BSP_UART_HANDLE.Instance )
    {
        /* 1. 把收到的字节交给应用 */
        if( g_rx_cb != NULL )
        {
            woken = g_rx_cb( g_rx_byte );
        }

        /* 2. 重新开启下一字节的接收（HAL 每次只接收我们指定的长度） */
        ( void ) HAL_UART_Receive_IT( &BSP_UART_HANDLE, &g_rx_byte, 1 );
    }

    /* 3. 如果回调里唤醒了更高优先级的任务，退出中断时立刻切换过去 */
    portYIELD_FROM_ISR( woken );
}

/* HAL 库回调：串口出错（最常见的是溢出错误 ORE —— 没来得及收的字节被覆盖了） */
void HAL_UART_ErrorCallback( UART_HandleTypeDef * huart )
{
    if( huart->Instance == BSP_UART_HANDLE.Instance )
    {
        __HAL_UART_CLEAR_OREFLAG( huart );
        ( void ) HAL_UART_Receive_IT( &BSP_UART_HANDLE, &g_rx_byte, 1 );
    }
}
