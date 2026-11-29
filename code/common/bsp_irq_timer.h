/*
 * bsp_irq_timer.h —— 周期性硬件中断源
 * ---------------------------------------------------------------------------
 * 学习“中断与任务如何配合”时，需要一个会定时打断任务的硬件中断。
 * 在 STM32 上，它由一个硬件定时器（默认 TIM2）产生；
 * 在 PC 模拟器上，由一个线程周期性触发“模拟中断”。
 *
 * 用法：
 *     bsp_irq_timer_start( 100, app_timer_isr );    // 100Hz：每 10ms 中断一次
 *
 *     BaseType_t app_timer_isr( void )              <- 运行在中断里！
 *     {
 *         BaseType_t woken = pdFALSE;
 *         xTaskNotifyFromISR( g_task_handle, 1U, eSetBits, &woken );
 *         return woken;
 *     }
 *
 * 钩子函数的返回值就是 xHigherPriorityTaskWoken，BSP 会据此决定是否切换任务。
 */

#ifndef BSP_IRQ_TIMER_H
#define BSP_IRQ_TIMER_H

#include "FreeRTOS.h"
#include "task.h"

#include <stdint.h>

/* 中断钩子函数类型：返回 0 = 不需要切换任务，非 0 = 需要切换 */
typedef BaseType_t ( * bsp_isr_hook_t )( void );

/* 启动周期中断：freq_hz 是频率（Hz），hook 是每次中断要调用的函数 */
void bsp_irq_timer_start( uint32_t freq_hz, bsp_isr_hook_t hook );

/* 停止周期中断 */
void bsp_irq_timer_stop( void );

/* 中断“分发”函数：需要在 CubeMX 生成的 TIM2_IRQHandler() 末尾（USER CODE TIM2_IRQn 1）
 * 调用一次。它负责执行 hook，并在需要时触发任务切换。 */
void bsp_irq_timer_dispatch( void );

#endif /* BSP_IRQ_TIMER_H */
