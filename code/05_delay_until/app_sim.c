/*
 * app_sim.c —— 本实验不需要外设，让它跑够 5 秒即可
 */

#include "sim_api.h"

void app_sim_setup( void )
{
    sim_set_run_seconds( 5.0 );

    sim_print( "\n[SIM] Chapter 05: compare DRIFT (period ~120ms) with EXACT (~100ms).\n\n" );
}
