/*
 * bsp_key.h —— 按键接口
 * ---------------------------------------------------------------------------
 * bsp_key_is_pressed() 返回的是“原始电平”，没有做消抖。
 * 消抖是应用层（任务）的事情，教程里会演示两种做法：
 *   - 第 04 章：用一个周期 20ms 的任务轮询；
 *   - 第 08 章：用信号量把“按下”事件通知给另一个任务。
 */

#ifndef BSP_KEY_H
#define BSP_KEY_H

void bsp_key_init( void );

/* 1 = 按键当前被按下，0 = 松开 */
int bsp_key_is_pressed( void );

#endif /* BSP_KEY_H */
