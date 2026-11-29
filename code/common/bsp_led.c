/*
 * bsp_led.c —— LED 驱动（STM32 HAL 版本）
 * ---------------------------------------------------------------------------
 * GPIO 的时钟、模式等硬件初始化由 CubeMX 在 gpio.c 的 MX_GPIO_Init() 里完成，
 * 这里只负责“控制亮灭”。
 */

#include "FreeRTOS.h"
#include "task.h"
#include "main.h"            /* HAL 库头文件（CubeMX 生成） */

#include "bsp_led.h"
#include "bsp_board.h"

void bsp_led_init( void )
{
    bsp_led_off();
}

void bsp_led_on( void )
{
    /* ACTIVE_LOW = 1 表示“低电平点亮”：输出 0 才亮 */
    HAL_GPIO_WritePin( BSP_LED_GPIO_PORT, BSP_LED_PIN,
                       ( BSP_LED_ACTIVE_LOW != 0 ) ? GPIO_PIN_RESET : GPIO_PIN_SET );
}

void bsp_led_off( void )
{
    HAL_GPIO_WritePin( BSP_LED_GPIO_PORT, BSP_LED_PIN,
                       ( BSP_LED_ACTIVE_LOW != 0 ) ? GPIO_PIN_SET : GPIO_PIN_RESET );
}

void bsp_led_toggle( void )
{
    HAL_GPIO_TogglePin( BSP_LED_GPIO_PORT, BSP_LED_PIN );
}
