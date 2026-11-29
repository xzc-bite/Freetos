/*
 * bsp_led.h —— LED 接口
 * ---------------------------------------------------------------------------
 * 底层引脚定义在 bsp_board.h 里，换成别的开发板时只需要改那一个文件。
 */

#ifndef BSP_LED_H
#define BSP_LED_H

/* 把 LED 初始化为“灭” */
void bsp_led_init( void );

void bsp_led_on( void );       /* 点亮 */
void bsp_led_off( void );      /* 熄灭 */
void bsp_led_toggle( void );   /* 翻转：亮变灭，灭变亮 */

#endif /* BSP_LED_H */
