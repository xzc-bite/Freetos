/*
 * bsp_led.c —— LED 驱动（PC 模拟器版本）
 * ---------------------------------------------------------------------------
 * 在 STM32 上，bsp_led_on() 会真的把 GPIO 拉高/拉低（见 code/common/bsp_led.c）；
 * 在 PC 上没有 LED，就用一行文字代替，方便从输出里观察任务的行为。
 */

#include "FreeRTOS.h"
#include "task.h"

#include "bsp_led.h"
#include "bsp_debug.h"   /* BSP_LOG() 宏定义在这里，漏掉会报 “undefined reference to BSP_LOG” */

static int g_led_on = 0;    /* 记录当前亮灭状态，0 = 灭 */

void bsp_led_init( void )
{
    g_led_on = 0;
}

void bsp_led_on( void )
{
    /* 只在状态发生变化时打印，避免重复调用时刷屏 */
    if( g_led_on == 0 )
    {
        g_led_on = 1;
        BSP_LOG( "LED", "ON     [*]" );
    }
}

void bsp_led_off( void )
{
    if( g_led_on != 0 )
    {
        g_led_on = 0;
        BSP_LOG( "LED", "OFF    [ ]" );
    }
}

void bsp_led_toggle( void )
{
    if( g_led_on != 0 )
    {
        bsp_led_off();
    }
    else
    {
        bsp_led_on();
    }
}
