/*
 * bsp_uart.c —— 串口驱动（PC 模拟器版本）
 * ---------------------------------------------------------------------------
 * 在 PC 上：
 *   - 发送  bsp_uart_send()       -> 把字节以十六进制打印出来
 *   - 接收  剧本 sim_uart_inject_at() 让模拟串口“收到”字节，
 *            每个字节都会触发一次模拟中断，并调用你注册的回调函数。
 *
 * 回调函数运行在“中断上下文”里 —— 只能调用带 FromISR 后缀的 FreeRTOS API。
 */

#include "FreeRTOS.h"
#include "task.h"

#include <stdint.h>
#include <stdio.h>       /* snprintf()：少了它，旧编译器会报 “implicit declaration” */

#include "bsp_uart.h"
#include "sim_api.h"
#include "sim_core.h"

static bsp_uart_rx_cb_t g_rx_cb = NULL;    /* 应用注册的“收到 1 字节”回调 */
static int              g_attached = 0;    /* 模拟中断是否已经登记 */

/* 模拟的“串口接收中断服务函数”。官方移植层约定：返回非 0 表示需要切换任务。 */
static uint32_t prv_uart_rx_isr( void )
{
    BaseType_t woken = pdFALSE;

    if( g_rx_cb != NULL )
    {
        woken = g_rx_cb( sim_uart_rx_byte_get() );
    }
    return ( uint32_t ) woken;
}

void bsp_uart_init( void )
{
    if( g_attached == 0 )
    {
        sim_irq_attach( SIM_IRQ_UART_RX, prv_uart_rx_isr );
        g_attached = 1;
    }
}

void bsp_uart_send( const uint8_t * data, uint16_t len )
{
    char    hex[ 256 ];
    int     used = 0;
    uint16_t i;

    hex[ 0 ] = '\0';
    for( i = 0; ( i < len ) && ( used < ( int ) sizeof( hex ) - 4 ); i++ )
    {
        used += snprintf( hex + used, sizeof( hex ) - used, ( i == 0U ) ? "%02X" : " %02X", data[ i ] );
    }
    sim_print( "[%6lu ms][UART TX ] %s\r\n", ( unsigned long ) xTaskGetTickCount(), hex );
}

void bsp_uart_set_rx_callback( bsp_uart_rx_cb_t cb )
{
    g_rx_cb = cb;

    /* 允许“先注册回调、后 init”，也允许“先 init、后注册回调” */
    if( ( g_attached == 0 ) && ( cb != NULL ) )
    {
        bsp_uart_init();
    }
}
