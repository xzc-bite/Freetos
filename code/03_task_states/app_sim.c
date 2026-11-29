/*
 * app_sim.c —— 只在 PC 模拟器上编译的“剧本”
 * 本实验不需要按键 / 串口，只要让它跑够久就能看到挂起和恢复。
 */

#include "sim_api.h"

void app_sim_setup( void )
{
    sim_set_run_seconds( 9.0 );

    sim_print( "\n[SIM] Chapter 03: watch task states, time slicing, suspend/resume.\n" );
    sim_print( "[SIM] At ~3s printer is suspended, at ~6s it is resumed.\n\n" );
}
