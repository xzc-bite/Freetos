/*
 * app_sim.c —— 不需要外设，留够时间看完两轮对比即可
 */

#include "sim_api.h"

void app_sim_setup( void )
{
    sim_set_run_seconds( 6.0 );

    sim_print( "\n[SIM] Chapter 09: round 1 uses a binary semaphore, round 2 uses a mutex.\n" );
    sim_print( "[SIM] Compare the \"GOT the lock after ... ms\" lines.\n\n" );
}
