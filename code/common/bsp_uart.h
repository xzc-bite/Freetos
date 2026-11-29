/*
 * bsp_uart.h —— 串口接口（中断接收，逐字节）
 * ---------------------------------------------------------------------------
 * 发送：bsp_uart_send()  阻塞发送，适合调试和偶尔发送的小数据包。
 * 接收：每收到 1 个字节，硬件产生一次中断，BSP 在中断里调用你注册的回调函数。
 *
 *       bsp_uart_set_rx_callback( app_uart_rx_isr );
 *
 *       BaseType_t app_uart_rx_isr( uint8_t byte )     <- 运行在中断里！
 *       {
 *           BaseType_t woken = pdFALSE;
 *           xQueueSendFromISR( g_queue, &byte, &woken );
 *           return woken;        // 把“是否需要切换任务”交给 BSP 处理
 *       }
 *
 * 为什么回调函数要“返回 woken”而不是直接写 portYIELD_FROM_ISR()？
 *   因为 portYIELD_FROM_ISR 是与“移植层”相关的宏，不同平台写法不同。
 *   让回调返回 woken、由 BSP 统一去触发切换，同一份 app 代码就既能跑在
 *   STM32 上，也能跑在 PC 模拟器上。
 */

#ifndef BSP_UART_H
#define BSP_UART_H

#include "FreeRTOS.h"
#include "task.h"

#include <stdint.h>

/* “收到 1 个字节”的回调函数类型。参数是收到的字节，返回值是 xHigherPriorityTaskWoken。 */
typedef BaseType_t ( * bsp_uart_rx_cb_t )( uint8_t byte );

void bsp_uart_init( void );

/* 阻塞发送 len 个字节 */
void bsp_uart_send( const uint8_t * data, uint16_t len );

/* 注册接收回调。必须在 bsp_uart_init() 之前或之后调用，两者顺序都可以。 */
void bsp_uart_set_rx_callback( bsp_uart_rx_cb_t cb );

#endif /* BSP_UART_H */
