/*
 * sim_core.h —— PC 模拟器内部接口（sim_core.c 与 sim_bsp 下的驱动文件之间使用）
 * ---------------------------------------------------------------------------
 * 写实验时不需要包含这个文件，请使用 sim_api.h。
 */

#ifndef SIM_CORE_H
#define SIM_CORE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 模拟中断号。内核自己占用了 0（任务切换请求）和 1（系统节拍），我们从 2 开始用。 */
#define SIM_IRQ_TICK       1U   /* 系统节拍；只在 sim_core.c 的“节拍补偿线程”里用 */
#define SIM_IRQ_TIMER      2U   /* bsp_irq_timer：周期性定时中断 */
#define SIM_IRQ_UART_RX    3U   /* bsp_uart：串口收到 1 个字节   */
#define SIM_IRQ_USER       4U   /* 留给实验自己使用             */

/* 登记一个“中断服务函数”。handler 的返回值：0 = 不需要切换任务，非 0 = 需要切换。
 * 这与 STM32 上 portYIELD_FROM_ISR(xHigherPriorityTaskWoken) 的语义完全一致。 */
void sim_irq_attach( uint32_t irq, uint32_t ( * handler )( void ) );

/* 在普通 Windows 线程里“触发”一个模拟中断（相当于外设产生了一次中断请求）。 */
void sim_irq_raise_from_thread( uint32_t irq );

/* 模拟串口当前收到的那个字节（供 bsp_uart.c 的中断函数读取）。 */
uint8_t sim_uart_rx_byte_get( void );

/* 模拟按键当前的电平：1 = 按下，0 = 松开。 */
int sim_key_is_pressed( void );

/* 按“模拟时间”等待若干个 tick（configTICK_RATE_HZ=1000 时 1 tick = 1ms）。
 * 用它代替 Sleep()，模拟外设的周期才和 FreeRTOS 的时钟一致。 */
void sim_wait_ticks( uint32_t ticks );

/* 模拟器的初始化与启动（由 sim_main.c 调用） */
void sim_core_init( void );     /* 控制台、高精度计数器、事件表 */
void sim_core_start( void );    /* 启动时间轴 / 看门狗 / 节拍补偿 线程 */

#ifdef __cplusplus
}
#endif

#endif /* SIM_CORE_H */
