/*
 * app_sim.c —— 综合项目剧本：50Hz 采样中断由 bsp_irq_timer 产生，
 * 通信中断由 CommTask 在 5.0 ~ 6.2 秒之间模拟。
 */

#include "sim_api.h"

void app_sim_setup( void )
{
    sim_set_run_seconds( 9.0 );

    sim_print( "\n[SIM] Chapter 15: a mini embodied-AI robot control pipeline.\n" );
    sim_print( "[SIM] ISR -> sensor -> fusion -> decision -> motor (+ watchdog, log).\n" );
    sim_print( "[SIM] At ~5s the uplink drops; expect a WATCHDOG timeout.\n\n" );
}
