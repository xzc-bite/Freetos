/*
 * app_sim.c —— 按键剧本：故意把两次按得非常近，演示二值信号量丢事件
 */

#include "sim_api.h"

void app_sim_setup( void )
{
    sim_set_run_seconds( 8.0 );

    /* 第 1.0s 按一次；紧接着 1.1s、1.2s 又连按两次。
     * 这三次都落在 worker 第一次处理的 300ms 窗口里，二值信号量只会记住其中一次，
     * 对比 WORKER 的 handled 次数和 "ISR sent" 次数就能看到丢事件。 */
    sim_key_press_at( 1000U, 60U );
    sim_key_press_at( 1100U, 60U );
    sim_key_press_at( 1200U, 60U );
    sim_key_press_at( 3000U, 100U );
    sim_key_press_at( 4600U, 100U );
    sim_key_press_at( 6200U, 100U );

    sim_print( "\n[SIM] Chapter 08: rapid key presses show that a binary semaphore loses events.\n" );
    sim_print( "[SIM] PRODUCER/CONSUMER show a counting semaphore saturating at 5.\n\n" );
}
