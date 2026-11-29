/*
 * bsp_irq_timer.c —— 周期性中断源（PC 模拟器版本）
 * ---------------------------------------------------------------------------
 * 很多章节需要一个“会定时打断任务的中断”来演示中断与任务之间的配合。
 * 在 STM32 上它是一个硬件定时器（TIM2）的更新中断；
 * 在 PC 上，用一个 Windows 线程定时触发模拟中断来代替。
 *
 * 用法：
 *     bsp_irq_timer_start( 100, my_isr );   // 100Hz，每 10ms 调用一次 my_isr()
 *
 * my_isr() 运行在“中断上下文”，它的返回值就是 xHigherPriorityTaskWoken。
 */

#include "FreeRTOS.h"
#include "task.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <stdint.h>

#include "bsp_irq_timer.h"
#include "sim_core.h"

static bsp_isr_hook_t     g_hook = NULL;        /* 应用注册的中断钩子 */
static uint32_t           g_period_ms = 1;      /* 中断周期 */
static volatile LONG      g_running = 0;

/* 模拟的“定时器更新中断服务函数” */
static uint32_t prv_timer_isr( void )
{
    BaseType_t woken = pdFALSE;

    if( g_hook != NULL )
    {
        woken = g_hook();
    }
    return ( uint32_t ) woken;
}

/* 这个线程扮演“硬件定时器外设”：每 g_period_ms 个 tick 拉一次中断请求。
 * 用 sim_wait_ticks() 而不是 Windows 的 Sleep()/WaitableTimer，
 * 是为了让中断频率和 FreeRTOS 的时钟保持一致（Windows 定时器会被系统降频）。 */
static DWORD prv_timer_thread( LPVOID arg )
{
    ( void ) arg;

    while( g_running != 0 )
    {
        sim_wait_ticks( g_period_ms );
        if( g_running != 0 )
        {
            sim_irq_raise_from_thread( SIM_IRQ_TIMER );
        }
    }
    return 0;
}

void bsp_irq_timer_start( uint32_t freq_hz, bsp_isr_hook_t hook )
{
    HANDLE h;

    if( ( freq_hz == 0U ) || ( hook == NULL ) )
    {
        return;
    }

    g_hook      = hook;
    g_period_ms = 1000U / freq_hz;

    if( g_period_ms == 0U )
    {
        g_period_ms = 1U;    /* PC 上最小周期 1ms，再快也模拟不准 */
    }

    sim_irq_attach( SIM_IRQ_TIMER, prv_timer_isr );

    g_running = 1;
    h = CreateThread( NULL, 0, prv_timer_thread, NULL, 0, NULL );
    ( void ) h;
}

void bsp_irq_timer_stop( void )
{
    g_running = 0;
}
