/*
 * app_sim.c —— 内存实验不需要外设
 */

#include "sim_api.h"

void app_sim_setup( void )
{
    sim_set_run_seconds( 6.0 );

    sim_print( "\n[SIM] Chapter 13: watch the HEAP numbers after each create/delete.\n\n" );
}
