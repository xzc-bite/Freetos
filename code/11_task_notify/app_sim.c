/*
 * app_sim.c —— 通知由 100Hz 模拟中断产生，无需额外剧本
 */

#include "sim_api.h"

void app_sim_setup( void )
{
    sim_set_run_seconds( 7.0 );

    sim_print( "\n[SIM] Chapter 11: task notifications (value / counting) from ISR and task.\n\n" );
}
