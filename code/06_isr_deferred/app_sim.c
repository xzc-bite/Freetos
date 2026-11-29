/*
 * app_sim.c —— 中断由 bsp_irq_timer_start() 产生，这里只需要设置运行时长
 */

#include "sim_api.h"

void app_sim_setup( void )
{
    sim_set_run_seconds( 6.0 );

    sim_print( "\n[SIM] Chapter 06: a 50 Hz simulated IRQ notifies HANDLER every 500 ms.\n" );
    sim_print( "[SIM] Watch how the ISR stays short and the work runs in task context.\n\n" );
}
