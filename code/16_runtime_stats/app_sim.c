/*
 * app_sim.c —— 注册空闲任务钩子（估算 CPU 空闲比例），见 docs/16 章
 */

#include "sim_api.h"

#include "app_config.h"
#include "app_tasks.h"

void app_sim_setup( void )
{
    sim_set_run_seconds( 8.0 );

    sim_set_idle_hook( app_idle_hook );

    sim_print( "\n[SIM] Chapter 16: vTaskList / run-time stats / stack high water mark.\n\n" );
}
