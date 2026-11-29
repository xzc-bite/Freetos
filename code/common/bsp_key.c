/*
 * bsp_key.c —— 按键驱动（STM32 HAL 版本）
 * ---------------------------------------------------------------------------
 * 只负责读取引脚电平，不做消抖（消抖在应用层做，见 docs/04、08 章）。
 */

#include "FreeRTOS.h"
#include "task.h"
#include "main.h"            /* HAL 库头文件（CubeMX 生成） */

#include "bsp_key.h"
#include "bsp_board.h"

void bsp_key_init( void )
{
    /* GPIO 输入模式的配置由 CubeMX 完成，这里没有额外的事情要做 */
}

int bsp_key_is_pressed( void )
{
    GPIO_PinState level = HAL_GPIO_ReadPin( BSP_KEY_GPIO_PORT, BSP_KEY_PIN );

#if ( BSP_KEY_ACTIVE_LOW != 0 )
    return ( level == GPIO_PIN_RESET ) ? 1 : 0;
#else
    return ( level == GPIO_PIN_SET ) ? 1 : 0;
#endif
}
