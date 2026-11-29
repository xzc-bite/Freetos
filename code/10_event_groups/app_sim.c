/*
 * app_sim.c —— 事件都由任务自己按时间触发，无需模拟外设
 */

#include "sim_api.h"

void app_sim_setup( void )
{
    sim_set_run_seconds( 7.0 );

    sim_print( "\n[SIM] Chapter 10: AND-wait / OR-wait / rendezvous (xEventGroupSync).\n\n" );
}
