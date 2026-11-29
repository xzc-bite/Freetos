/*
 * app_sim.c —— 只在 PC 模拟器上编译的“剧本”
 * ---------------------------------------------------------------------------
 * 这个文件不会出现在 STM32 工程里。它负责安排模拟外设的行为，
 * 这样不用开发板也能看到实验效果。可用的函数见 pc_sim/sim_api.h。
 */

#include "sim_api.h"

void app_sim_setup( void )
{
    /* 运行 6 秒后自动退出（0 = 一直运行，按 Ctrl+C 结束） */
    sim_set_run_seconds( 6.0 );

    sim_print( "\n[SIM] This example needs no simulated peripherals. Just watch the two tasks run.\n\n" );
}
