/*
 * bsp_irq_timer.c —— 周期性硬件中断源（STM32 HAL 版本，默认使用 TIM2）
 * ---------------------------------------------------------------------------
 * 原理：
 *   bsp_irq_timer_start( 100, hook ) 做了三件事：
 *     1. 根据想要的频率，算出定时器的预分频系数(PSC)和自动重装值(ARR)；
 *     2. 以“中断方式”启动定时器；
 *     3. 之后每隔 1/freq 秒，硬件产生一次“更新中断”：
 *
 *   TIM2_IRQHandler()                         <- CubeMX 生成在 stm32f4xx_it.c / stm32f1xx_it.c
 *        ├─ HAL_TIM_IRQHandler(&htim2)        <- CubeMX 生成
 *        └─ bsp_irq_timer_dispatch()          <- ★ 需要你手动加在 USER CODE TIM2_IRQn 1 里
 *                ├─ 调用应用注册的 hook（在中断里！只能用 FromISR 版本的 API）
 *                └─ portYIELD_FROM_ISR(woken)
 *
 * CubeMX 里需要做的事（见 docs/02、06 章）：
 *   1. 启用 TIM2，时钟源选 Internal Clock，勾选 “TIM2 global interrupt”；
 *   2. TIM2 中断优先级数值必须 >= 5（例如 5），原因见 docs/06 章；
 *   3. 生成代码后，在 stm32f4xx_it.c 的 TIM2_IRQHandler() 里加一行（如下）：
 *
 *          void TIM2_IRQHandler( void )
 *          {
 *            HAL_TIM_IRQHandler( &htim2 );
 *            / * USER CODE BEGIN TIM2_IRQn 1 * /
 *            bsp_irq_timer_dispatch();          <- 就加这一行
 *            / * USER CODE END TIM2_IRQn 1 * /
 *          }
 *
 * 没用到周期中断的实验可以不做第 1、3 步。
 * 本教程里 docs/06、07、11、15 章的示例用到了周期中断，其余章节用不到。
 */

#include "FreeRTOS.h"
#include "task.h"
#include "main.h"            /* HAL 库头文件（CubeMX 生成） */

#include "bsp_irq_timer.h"
#include "bsp_board.h"

static bsp_isr_hook_t g_hook = NULL;    /* 应用注册的中断钩子 */

/* 读取定时器真正的工作时钟。
 * TIM2 挂在 APB1 总线上：如果 APB1 的预分频系数不是 1，定时器时钟 = PCLK1 x 2。 */
static uint32_t prv_get_tim_clk( void )
{
    uint32_t pclk1 = HAL_RCC_GetPCLK1Freq();

#if defined( STM32F0 ) || defined( STM32F1 ) || defined( STM32F3 ) || \
    defined( STM32F4 ) || defined( STM32F7 ) || defined( STM32G4 ) || defined( STM32L4 )
    if( ( RCC->CFGR & RCC_CFGR_PPRE1 ) != RCC_CFGR_PPRE1_DIV1 )
    {
        pclk1 *= 2U;
    }
#else
    /* 其它系列请对照参考手册修改这里（H7 的 TIM2 在 APB1，宏名是 RCC_D1CFGR_PPRE1） */
#endif
    return pclk1;
}

/* 根据定时器时钟和目标频率，计算 PSC、ARR。
 * 定时器的计数节奏 = 定时器时钟 / (PSC + 1)，数到 ARR 产生一次中断：
 *     中断频率 = 定时器时钟 / ( (PSC + 1) * ARR )
 * PSC 和 ARR 都是 16 位数（最大 65536 分频 / 计数 65536）。 */
static void prv_calc_psc_arr( uint32_t tim_clk_hz, uint32_t freq_hz, uint32_t * psc, uint32_t * arr )
{
    uint32_t total_div = tim_clk_hz / freq_hz;    /* 一共需要分频多少倍 */
    uint32_t p = total_div / 65536U;              /* 优先让 ARR 大一点，频率更精确 */

    if( p > 65535U )
    {
        p = 65535U;
    }

    *psc = p;
    *arr = total_div / ( p + 1U );

    if( *arr == 0U )
    {
        *arr = 1U;
    }
    if( *arr > 65536U )
    {
        *arr = 65536U;
    }
}

void bsp_irq_timer_start( uint32_t freq_hz, bsp_isr_hook_t hook )
{
    TIM_HandleTypeDef * htim = &BSP_IRQ_TIMER_HANDLE;
    uint32_t psc;
    uint32_t arr;

    if( ( freq_hz == 0U ) || ( hook == NULL ) )
    {
        return;
    }

    g_hook = hook;
    prv_calc_psc_arr( prv_get_tim_clk(), freq_hz, &psc, &arr );

    /* 1. 先停掉定时器（如果之前启动过），再修改参数 */
    ( void ) HAL_TIM_Base_Stop_IT( htim );

    __HAL_TIM_SET_PRESCALER( htim, psc );
    __HAL_TIM_SET_AUTORELOAD( htim, arr - 1U );

    /* 2. PSC 的值要等到下一次“更新事件”才会装进影子寄存器生效。
     *    这里手动制造一次更新事件，再把更新标志清掉，避免一启动就多出一次假中断。 */
    HAL_TIM_GenerateEvent( htim, TIM_EVENTSOURCE_UPDATE );
    __HAL_TIM_CLEAR_FLAG( htim, TIM_FLAG_UPDATE );

    /* 3. 启动定时器，并使能它的更新中断 */
    ( void ) HAL_TIM_Base_Start_IT( htim );
}

void bsp_irq_timer_stop( void )
{
    ( void ) HAL_TIM_Base_Stop_IT( &BSP_IRQ_TIMER_HANDLE );
}

/* TIM2 的中断服务函数最后调用这里（见文件顶部的说明）。
 * 注意 —— 本函数运行在中断里！ */
void bsp_irq_timer_dispatch( void )
{
    BaseType_t woken = pdFALSE;

    if( g_hook != NULL )
    {
        woken = g_hook();
    }

    /* 如果钩子唤醒了更高优先级的任务，退出中断时立刻切换过去 */
    portYIELD_FROM_ISR( woken );
}
