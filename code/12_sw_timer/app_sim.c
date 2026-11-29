/*
 * app_sim.c —— 定时器行为由代码本身控制，无需外设剧本
 */

#include "sim_api.h"

void app_sim_setup( void )
{
    sim_set_run_seconds( 8.0 );

    sim_print( "\n[SIM] Chapter 12: one-shot / auto-reload / change period / watchdog timer.\n" );
    sim_print( "[SIM] Timer callbacks run in the daemon task: never block inside them!\n\n" );
}
