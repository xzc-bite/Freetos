/*
 * bsp_key.c —— 按键驱动（PC 模拟器版本）
 * ---------------------------------------------------------------------------
 * 在 PC 上，“按键”由剧本函数 sim_key_press_at() 控制：
 *     sim_key_press_at( 2000, 100 );   // 第 2000ms 按下，100ms 后松开
 * 在 STM32 上，bsp_key_is_pressed() 读的是真实的 GPIO 电平。
 */

#include "FreeRTOS.h"
#include "task.h"

#include "bsp_key.h"
#include "sim_core.h"

void bsp_key_init( void )
{
    /* PC 上没有需要初始化的东西 */
}

int bsp_key_is_pressed( void )
{
    return sim_key_is_pressed();
}
