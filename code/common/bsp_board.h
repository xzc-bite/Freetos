/*
 * bsp_board.h —— 板级引脚配置（只有 STM32 版本的 BSP 会用到）
 * ---------------------------------------------------------------------------
 * ★ 换开发板时，只需要改这一个文件！★
 *
 * 下面的默认值适用于：
 *   - STM32F103C8T6 最小系统板（Blue Pill）、正点原子 Mini 板：LED = PC13，按下为低电平
 *   - 按键 = PA0（WK_UP），按下为高电平
 *
 * 其它常见开发板：
 *   - 野火 指南者（F103ZE）    ：LED 在 PB0（绿）/ PB1（蓝）/ PB5（红），按下为低电平
 *   - 正点原子 探索者（F407ZG） ：LED 在 PF9 / PF10，按下为低电平；按键 KEY0 = PE4 按下为低
 *   - 正点原子 战舰（F103ZE）   ：LED 在 PB5（红）/ PE5（绿），按下为低电平
 *
 * 注意：这里只是“告诉 BSP 引脚接在哪”，GPIO/串口/定时器的硬件初始化
 *       （时钟、模式、NVIC……）仍然由 STM32CubeMX 完成，见 docs/02 章。
 */

#ifndef BSP_BOARD_H
#define BSP_BOARD_H

/* ------------------------------ LED ------------------------------ */
#define BSP_LED_GPIO_PORT        GPIOC
#define BSP_LED_PIN              GPIO_PIN_13
#define BSP_LED_ACTIVE_LOW       1        /* 1 = 低电平点亮（灌电流接法），0 = 高电平点亮 */

/* ------------------------------ 按键 ------------------------------ */
#define BSP_KEY_GPIO_PORT        GPIOA
#define BSP_KEY_PIN              GPIO_PIN_0
#define BSP_KEY_ACTIVE_LOW       0        /* 1 = 按下为低电平，0 = 按下为高电平 */

/* ------------------------------ 串口 ------------------------------ */
/* 调试串口（printf 输出）和协议收发共用同一个串口。
 * 如果想分开（例如 USART1 打印日志、USART2 接上位机），
 * 把下面的 BSP_UART_HANDLE 改成 huart2，并在 CubeMX 里启用 USART2 即可。 */
#define BSP_UART_HANDLE          huart1

/* ------------------------ 周期性中断定时器 ------------------------- */
/* bsp_irq_timer_start() 使用的硬件定时器，需要在 CubeMX 里启用它的中断（见 docs/06 章） */
#define BSP_IRQ_TIMER_HANDLE     htim2

#endif /* BSP_BOARD_H */
