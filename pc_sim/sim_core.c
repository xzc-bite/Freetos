/*
 * sim_core.c —— PC 模拟器的“主板”：控制台、模拟中断、模拟外设的时间轴
 * ---------------------------------------------------------------------------
 * 在真实的 STM32 上：
 *   - 每个任务跑在同一个 Cortex-M 核上，靠 PendSV 中断切换上下文；
 *   - 外设（串口、定时器）真的会产生电信号中断。
 * 在 PC 模拟器上：
 *   - 官方移植层（FreeRTOS-Kernel/portable/MSVC-MingW）用 Windows 线程模拟任务，
 *     用一个高优先级线程统一处理“模拟中断”；
 *   - 本文件负责“导演”外设：按时间轴按键、往串口“喂”字节、周期性地触发定时中断。
 *
 * 这个文件属于模拟器基础设施，学习 FreeRTOS 时不需要读它。
 */

#include "FreeRTOS.h"
#include "task.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <stdio.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>

#include "sim_api.h"
#include "sim_core.h"

/*===========================================================================*
 *                              内部数据
 *===========================================================================*/

#define SIM_MAX_EVENTS      128     /* 最多能安排多少个“剧本事件” */
#define SIM_UART_CHUNK      32      /* 一次串口注入最多携带多少字节 */
#define SIM_UART_GAP_MS     1       /* 相邻两个字节的间隔，模拟真实串口逐字节到达 */

/* 剧本事件的类型 */
#define SIM_EV_KEY_DOWN     1U
#define SIM_EV_KEY_UP       2U
#define SIM_EV_UART         3U

typedef struct
{
    uint32_t at_ms;                 /* 什么时候发生 */
    uint8_t  type;                  /* SIM_EV_xxx */
    uint8_t  done;                  /* 是否已经执行过 */
    uint16_t len;                   /* UART 事件的字节数 */
    uint8_t  data[ SIM_UART_CHUNK ];/* UART 事件的数据 */
} sim_event_t;

static HANDLE              g_hstdout = NULL;         /* 标准输出句柄 */
static CRITICAL_SECTION    g_ev_cs;                  /* 保护事件表 */
static HANDLE              g_ev_event = NULL;        /* 有新事件时唤醒时间轴线程 */
static sim_event_t         g_events[ SIM_MAX_EVENTS ];
static int                 g_event_count = 0;

static LARGE_INTEGER       g_t0;                     /* 模拟器启动时刻 */
static LARGE_INTEGER       g_qpc_freq;               /* 高精度计数器频率 */

static volatile int32_t    g_key_pressed = 0;        /* 模拟按键：1 = 按下 */
static volatile uint8_t    g_uart_rx_byte = 0;       /* 模拟串口刚收到的字节 */

static volatile LONG       g_run_ms = 10000;         /* 运行时长，0 = 不自动退出 */
static void ( * volatile g_idle_hook )( void ) = NULL;

/*===========================================================================*
 *                              对外：打印与时间
 *===========================================================================*/

/* 一次 WriteFile 写完一整行，Windows 保证同一次写入的内容不会被别的线程插队，
 * 所以多个任务同时打印也不会“串行”。 */
void sim_print( const char * fmt, ... )
{
    char    buf[ 1024 ];
    va_list ap;
    int     n;
    DWORD   written = 0;

    va_start( ap, fmt );
    n = vsnprintf( buf, sizeof( buf ), fmt, ap );
    va_end( ap );

    if( n < 0 )
    {
        return;
    }
    if( n > ( int ) sizeof( buf ) - 1 )
    {
        n = ( int ) sizeof( buf ) - 1;
    }
    ( void ) WriteFile( g_hstdout, buf, ( DWORD ) n, &written, NULL );
}

uint32_t sim_ms( void )
{
    LARGE_INTEGER now;

    QueryPerformanceCounter( &now );
    return ( uint32_t ) ( ( now.QuadPart - g_t0.QuadPart ) * 1000 / g_qpc_freq.QuadPart );
}

/* “模拟时间”：直接用 FreeRTOS 的 tick 计数。日志里的时间戳、vTaskDelay()、
 * 剧本里 at_ms 的单位全是它，三者必须统一，否则事件会错位。
 * configTICK_RATE_HZ = 1000，所以 1 tick = 1 模拟毫秒。 */
static uint32_t prv_sim_ms( void )
{
    return ( uint32_t ) xTaskGetTickCount();
}

/* 等待“模拟时间”走过 ticks 个 tick。
 * 用 Sleep(0)（主动让出 CPU）而不是 Sleep(1)，这样不受 Windows
 * 定时器分辨率影响，短到 1ms 的间隔也能对齐。 */
void sim_wait_ticks( uint32_t ticks )
{
    uint32_t start = prv_sim_ms();

    while( ( prv_sim_ms() - start ) < ticks )
    {
        Sleep( 0 );
    }
}

unsigned long long sim_hrt_ticks( void )
{
    LARGE_INTEGER now;

    QueryPerformanceCounter( &now );
    return ( unsigned long long ) ( now.QuadPart - g_t0.QuadPart );
}

/*===========================================================================*
 *                              对外：剧本
 *===========================================================================*/

/* 把一个事件按时间先后插入事件表 */
static void prv_add_event( const sim_event_t * ev )
{
    int i;
    int pos;

    EnterCriticalSection( &g_ev_cs );

    if( g_event_count < SIM_MAX_EVENTS )
    {
        /* 找到插入位置：保持 at_ms 从小到大 */
        pos = g_event_count;
        for( i = 0; i < g_event_count; i++ )
        {
            if( g_events[ i ].at_ms > ev->at_ms )
            {
                pos = i;
                break;
            }
        }
        for( i = g_event_count; i > pos; i-- )
        {
            g_events[ i ] = g_events[ i - 1 ];
        }
        g_events[ pos ] = *ev;
        g_event_count++;
    }
    LeaveCriticalSection( &g_ev_cs );
    ( void ) SetEvent( g_ev_event );
}

void sim_set_run_seconds( double seconds )
{
    if( seconds <= 0.0 )
    {
        g_run_ms = 0;
    }
    else
    {
        g_run_ms = ( LONG ) ( seconds * 1000.0 );
    }
}

void sim_key_press_at( uint32_t at_ms, uint32_t hold_ms )
{
    sim_event_t ev;

    memset( &ev, 0, sizeof( ev ) );
    ev.type = SIM_EV_KEY_DOWN;
    ev.at_ms = at_ms;
    prv_add_event( &ev );

    ev.type = SIM_EV_KEY_UP;
    ev.at_ms = at_ms + hold_ms;
    prv_add_event( &ev );
}

void sim_uart_inject_at( uint32_t at_ms, const void * data, uint16_t len )
{
    sim_event_t ev;
    const uint8_t * p = ( const uint8_t * ) data;

    while( len > 0U )
    {
        memset( &ev, 0, sizeof( ev ) );
        ev.type = SIM_EV_UART;
        ev.at_ms = at_ms;
        ev.len = ( len > SIM_UART_CHUNK ) ? SIM_UART_CHUNK : len;
        memcpy( ev.data, p, ev.len );

        prv_add_event( &ev );

        p   += ev.len;
        len = ( uint16_t ) ( len - ev.len );
        /* 如果数据太长需要拆成多段，后一段的时间顺延，保证按顺序到达 */
        at_ms += 1000U;
    }
}

void sim_set_idle_hook( void ( * fn )( void ) )
{
    g_idle_hook = fn;
}

/*===========================================================================*
 *                              对外：模拟中断 / 模拟外设状态
 *===========================================================================*/

void sim_irq_attach( uint32_t irq, uint32_t ( * handler )( void ) )
{
    /* 官方移植层提供的函数：登记第 irq 号模拟中断的处理函数 */
    vPortSetInterruptHandler( irq, handler );
}

void sim_irq_raise_from_thread( uint32_t irq )
{
    /* 官方移植层提供的函数：从一个普通 Windows 线程里“拉高中断请求线”。
     * 中断处理函数会在高优先级的“中断线程”里被执行，就像真的进了中断一样。 */
    vPortGenerateSimulatedInterruptFromWindowsThread( irq );
}

uint8_t sim_uart_rx_byte_get( void )
{
    return g_uart_rx_byte;
}

int sim_key_is_pressed( void )
{
    return ( g_key_pressed != 0 ) ? 1 : 0;
}

/*===========================================================================*
 *                              内部：时间轴线程
 *===========================================================================*/

/* 以字符串形式打印一段字节的十六进制，例如 "AA 55 01" */
static void prv_hex_dump( const uint8_t * data, uint16_t len, char * out, size_t out_size )
{
    size_t used = 0;
    uint16_t i;

    out[ 0 ] = '\0';
    for( i = 0; ( i < len ) && ( used + 4 < out_size ); i++ )
    {
        used += ( size_t ) snprintf( out + used, out_size - used, ( i == 0U ) ? "%02X" : " %02X", data[ i ] );
    }
}

static DWORD prv_timeline_thread( LPVOID arg )
{
    ( void ) arg;

    for( ;; )
    {
        int      idx = -1;
        uint32_t now = prv_sim_ms();   /* 与 BSP_LOG 的时间戳、vTaskDelay 使用同一时钟 */
        uint32_t best_at = 0;
        int      i;
        sim_event_t ev;

        /* 1. 找到“最早、还没执行”的事件 */
        EnterCriticalSection( &g_ev_cs );
        for( i = 0; i < g_event_count; i++ )
        {
            if( ( g_events[ i ].done == 0U ) && ( ( idx < 0 ) || ( g_events[ i ].at_ms < best_at ) ) )
            {
                idx = i;
                best_at = g_events[ i ].at_ms;
            }
        }
        if( idx >= 0 )
        {
            /* 2. 时间到了：把它取出来并标记为已执行 */
            if( best_at <= now )
            {
                ev = g_events[ idx ];
                g_events[ idx ].done = 1U;
                idx = -2;
            }
        }
        LeaveCriticalSection( &g_ev_cs );

        if( idx == -1 )
        {
            /* 没有事件了：等一等（有新事件会被唤醒） */
            WaitForSingleObject( g_ev_event, 200 );
        }
        else if( idx >= 0 )
        {
            /* 事件还没到时间。
             * best_at - now 是“模拟毫秒”，WaitForSingleObject 用的是真实毫秒，
             * 两者未必 1:1，所以每次最多等 10ms 再回来复查，避免事件被推迟。 */
            uint32_t left = best_at - now;

            WaitForSingleObject( g_ev_event, ( left > 10U ) ? 10U : left );
        }
        else
        {
            /* 3. 执行事件 */
            if( ev.type == SIM_EV_KEY_DOWN )
            {
                g_key_pressed = 1;
                sim_print( "[SIM] key    : pressed\r\n" );
            }
            else if( ev.type == SIM_EV_KEY_UP )
            {
                g_key_pressed = 0;
                sim_print( "[SIM] key    : released\r\n" );
            }
            else if( ev.type == SIM_EV_UART )
            {
                char hex[ SIM_UART_CHUNK * 3 + 1 ];

                prv_hex_dump( ev.data, ev.len, hex, sizeof( hex ) );
                sim_print( "[SIM] uart rx: %s\r\n", hex );

                /* 逐字节“送进”串口，每个字节触发一次接收中断 */
                for( i = 0; i < ( int ) ev.len; i++ )
                {
                    g_uart_rx_byte = ev.data[ i ];
                    sim_irq_raise_from_thread( SIM_IRQ_UART_RX );
                    sim_wait_ticks( SIM_UART_GAP_MS );   /* 用模拟时间控制字节间隔 */
                }
            }
        }
    }

    return 0;    /* 死循环理论上走不到这里，写上只是让编译器不报 “no return statement” */
}

/*===========================================================================*
 *                              内部：看门狗线程
 *===========================================================================*/

static DWORD prv_watchdog_thread( LPVOID arg )
{
    LONG     run_ms;
    uint32_t wall_start;
    uint32_t wall_cap;

    ( void ) arg;

    /* 官方移植层启动调度器时会把本进程设成“实时优先级”，模拟器跑飞时可能拖慢电脑。
     * 等调度器起来之后，这里把进程优先级降回“高”，任务之间的相对优先级不受影响。 */
    Sleep( 300 );
    ( void ) SetPriorityClass( GetCurrentProcess(), HIGH_PRIORITY_CLASS );

    run_ms = g_run_ms;

    if( run_ms == 0 )
    {
        /* 0 = 一直运行，由用户按 Ctrl+C 结束 */
        Sleep( INFINITE );
    }
    else
    {
        wall_start = sim_ms();                              /* 真实时间，只作安全兜底 */
        wall_cap   = ( uint32_t ) run_ms * 8U + 10000U;

        /* ★ 按“模拟时间”结束，而不是按真实时间 Sleep()。
         * Windows 上 FreeRTOS 的 tick 可能比真实时间慢，若按真实时间结束，
         * 实验常常只跑了一半就被杀掉（表现为日志在 3 秒处突然停住）。 */
        for( ;; )
        {
            Sleep( 20 );

            if( prv_sim_ms() >= ( uint32_t ) run_ms )
            {
                break;
            }
            if( ( sim_ms() - wall_start ) > wall_cap )
            {
                sim_print( "[SIM] WARNING: simulation stalled, safety timeout reached.\r\n" );
                break;
            }
        }
    }

    sim_print( "\r\n[SIM] ----------------------------------------------------------\r\n" );
    sim_print( "[SIM] %ld ms (simulated) elapsed, simulation finished. Bye!\r\n", run_ms );
    ( void ) TerminateProcess( GetCurrentProcess(), 0 );
    return 0;
}

/*===========================================================================*
 *                          内部：节拍补偿线程
 * ---------------------------------------------------------------------------
 * 官方 Windows 移植层用 CreateWaitableTimer 每 1ms 产生一次系统节拍。
 * 但 Windows 10/11 会在进程运行几秒后把高精度定时器降频到约 15.6ms，
 * 于是 tick 会突然变成真实时间的 1/16，实验看起来就像“卡死”了。
 *
 * 这里用不受定时器分辨率影响的 QueryPerformanceCounter 作为基准：
 * 只要发现 tick 落后于真实时间，就补发一次系统节拍中断，
 * 保证 “1 tick ≈ 1 毫秒”，让所有实验的时间轴可信。
 * 注意：这个线程只存在于 PC 模拟器里，和 FreeRTOS 本身的知识无关。
 *===========================================================================*/
static DWORD prv_tick_pump_thread( LPVOID arg )
{
    ( void ) arg;

    for( ;; )
    {
        uint32_t wall = sim_ms();
        uint32_t tick = prv_sim_ms();

        if( tick + 1U < wall )
        {
            sim_irq_raise_from_thread( SIM_IRQ_TICK );
            Sleep( 0 );                 /* 落后时主动让出 CPU，尽快追上 */
        }
        else
        {
            Sleep( 1 );                 /* 已同步，正常休眠 */
        }
    }

    return 0;
}

/*===========================================================================*
 *                       FreeRTOS 要求应用程序提供的钩子函数
 *===========================================================================*/

/* 空闲任务每转一圈都会调用它。这里睡 1ms，避免空闲任务把一个 CPU 核跑满。 */
void vApplicationIdleHook( void )
{
    void ( * fn )( void ) = g_idle_hook;

    if( fn != NULL )
    {
        fn();
    }
    Sleep( 1 );
}

/* 内核堆（heap_4）内存不够时调用 */
void vApplicationMallocFailedHook( void )
{
    sim_print( "\r\n[SIM] FATAL: malloc failed - FreeRTOS heap is too small!\r\n" );
    ( void ) TerminateProcess( GetCurrentProcess(), 2 );
}

/* configASSERT 失败时调用：说明代码里出现了严重的逻辑错误 */
void sim_assert_failed( const char * file, int line )
{
    sim_print( "\r\n[SIM] ASSERT FAILED: %s, line %d\r\n", file, line );
    ( void ) TerminateProcess( GetCurrentProcess(), 3 );
}

/*===========================================================================*
 *                              初始化与启动
 *===========================================================================*/

void sim_core_init( void )
{
    g_hstdout = GetStdHandle( STD_OUTPUT_HANDLE );
    SetConsoleOutputCP( CP_UTF8 );

    /* 关闭 stdout 缓冲：这样即使用 printf() 打印，进程被看门狗结束前也不会丢内容 */
    ( void ) setvbuf( stdout, NULL, _IONBF, 0 );

    InitializeCriticalSection( &g_ev_cs );
    g_ev_event = CreateEvent( NULL, FALSE, FALSE, NULL );

    QueryPerformanceCounter( &g_t0 );
    QueryPerformanceFrequency( &g_qpc_freq );

    sim_print( "==================================================================\r\n" );
    sim_print( " FreeRTOS PC Simulator   (Kernel %s, 1 tick = 1 ms)\r\n", tskKERNEL_VERSION_NUMBER );
    sim_print( " NOTE: timings are approximate because this runs on Windows.\r\n" );
    sim_print( "==================================================================\r\n\r\n" );
}

void sim_core_start( void )
{
    HANDLE h;

    h = CreateThread( NULL, 0, prv_timeline_thread, NULL, 0, NULL );
    ( void ) h;
    h = CreateThread( NULL, 0, prv_watchdog_thread, NULL, 0, NULL );
    ( void ) h;
    h = CreateThread( NULL, 0, prv_tick_pump_thread, NULL, 0, NULL );
    ( void ) h;
}
