/*
 * app_sim.c —— 采样数据由 100Hz 模拟中断产生，无需额外剧本
 */

#include "sim_api.h"

void app_sim_setup( void )
{
    sim_set_run_seconds( 7.0 );

    sim_print( "\n[SIM] Chapter 07: 100 Hz IRQ fills a queue, PROCESS consumes it.\n" );
    sim_print( "[SIM] At ~2s HOG blocks the consumer for 300ms -> queue overflows.\n\n" );
}
