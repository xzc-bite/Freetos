/*
 * app_sim.c —— 竞态与保护全部由任务自己制造，无需外设
 */

#include "sim_api.h"

void app_sim_setup( void )
{
    sim_set_run_seconds( 6.0 );

    sim_print( "\n[SIM] Chapter 14: compare shared counter results in 3 phases.\n\n" );
}
