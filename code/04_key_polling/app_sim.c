/*
 * app_sim.c —— 按键剧本
 * sim_key_press_at(时刻, 持续时间)：到点把模拟按键按下，到点松开。
 * 120ms 的按下时间约等于 6 次 20ms 采样，足够触发 3 次采样的消抖。
 */

#include "sim_api.h"

void app_sim_setup( void )
{
    sim_set_run_seconds( 8.0 );

    sim_key_press_at( 1000U, 120U );
    sim_key_press_at( 2600U, 120U );
    sim_key_press_at( 4200U, 120U );
    sim_key_press_at( 5800U, 120U );

    sim_print( "\n[SIM] Chapter 04: 4 simulated key presses; watch POLL / BUSY / BEAT.\n" );
    sim_print( "[SIM] During BUSY busy-wait, the low-priority BEAT stops printing.\n\n" );
}
