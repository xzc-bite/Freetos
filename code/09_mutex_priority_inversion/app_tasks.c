/*
 * app_tasks.c —— 优先级反转与互斥量
 * ---------------------------------------------------------------------------
 * 现象：低优先级任务 L 拿着共享资源，高优先级任务 H 想用这个资源只好等着。
 *       这时一个中优先级任务 M 开始空转，因为 M 比 L 优先，L 被抢走 CPU，
 *       于是 H 要等 M 跑完才能继续 —— “高优先级反被中优先级卡住”。
 *
 * 两轮对比：
 *   第 1 轮用【二值信号量】当锁：没有优先级继承，H 被拖很久；
 *   第 2 轮用【互斥量】当锁   ：L 拿锁期间被临时提升到 H 的优先级，
 *                              M 抢不到 CPU，H 很快就能拿到锁。
 *
 * ★ 记住这条规则：保护“共享资源”必须用互斥量，不要用二值信号量。
 *   二值信号量适合做“事件通知”（第 08 章），互斥量适合做“上锁”（本章）。
 */

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

#include <stdint.h>

#include "app_config.h"
#include "app_tasks.h"
#include "bsp_debug.h"

/* 忙等 ms 毫秒（模拟“占用共享资源干活”），期间任务一直占着 CPU */
static void prv_busy_ms( uint32_t ms )
{
    TickType_t start = xTaskGetTickCount();

    while( ( xTaskGetTickCount() - start ) < pdMS_TO_TICKS( ms ) )
    {
        /* 空转 */
    }
}

/* 低优先级任务：先拿锁，抱着锁干活 */
static void prv_low_task( void * arg )
{
    round_ctx_t * ctx = ( round_ctx_t * ) arg;

    vTaskDelay( pdMS_TO_TICKS( LOW_START_MS ) );

    ( void ) xSemaphoreTake( ctx->lock, portMAX_DELAY );
    BSP_LOG( "L", "[%s] got the lock, working %u ms",
             ctx->tag, ( unsigned int ) LOW_HOLD_MS );

    prv_busy_ms( LOW_HOLD_MS );

    ( void ) xSemaphoreGive( ctx->lock );
    BSP_LOG( "L", "[%s] released the lock", ctx->tag );

    vTaskDelete( NULL );    /* 任务函数永不 return，做完就删除自己 */
}

/* 高优先级任务：稍晚一点想拿同一把锁，记录等了多久 */
static void prv_high_task( void * arg )
{
    round_ctx_t * ctx = ( round_ctx_t * ) arg;
    TickType_t    t0;

    vTaskDelay( pdMS_TO_TICKS( HIGH_START_MS ) );

    BSP_LOG( "H", "[%s] want the lock NOW (highest priority)", ctx->tag );
    t0 = xTaskGetTickCount();

    ( void ) xSemaphoreTake( ctx->lock, portMAX_DELAY );

    BSP_LOG( "H", "[%s] GOT the lock after %lu ms  <-- compare the two rounds",
             ctx->tag, ( unsigned long ) ( xTaskGetTickCount() - t0 ) );

    ( void ) xSemaphoreGive( ctx->lock );
    vTaskDelete( NULL );
}

/* 中优先级任务：不需要锁，只是来抢 CPU 的“捣乱者” */
static void prv_mid_task( void * arg )
{
    round_ctx_t * ctx = ( round_ctx_t * ) arg;

    vTaskDelay( pdMS_TO_TICKS( MID_START_MS ) );

    BSP_LOG( "M", "[%s] busy loop START (I do not need the lock)", ctx->tag );
    prv_busy_ms( MID_BUSY_MS );
    BSP_LOG( "M", "[%s] busy loop END", ctx->tag );

    vTaskDelete( NULL );
}

/* 递归互斥量：同一个任务可以重复上锁，give 的次数必须和 take 一样多。
 * 普通互斥量重复 take 会把自己锁死（死锁），递归版本不会。 */
static void prv_nested( SemaphoreHandle_t m, int depth )
{
    ( void ) xSemaphoreTakeRecursive( m, portMAX_DELAY );
    BSP_LOG( "REC", "nested take, depth=%d", depth );

    if( depth > 1 )
    {
        prv_nested( m, depth - 1 );
    }

    ( void ) xSemaphoreGiveRecursive( m );
    BSP_LOG( "REC", "nested give, depth=%d", depth );
}

void DirectorTask( void * arg )
{
    round_ctx_t        ctx;
    SemaphoreHandle_t  recursive_mutex;
    BaseType_t         ret;
    int                round;

    ( void ) arg;

    /* --- 先演示递归互斥量 ------------------------------------------------ */
    recursive_mutex = xSemaphoreCreateRecursiveMutex();
    configASSERT( recursive_mutex != NULL );
    prv_nested( recursive_mutex, 3 );
    vSemaphoreDelete( recursive_mutex );

    /* --- 两轮优先级反转对比 ---------------------------------------------- */
    for( round = 1; round <= 2; round++ )
    {
        if( round == 1 )
        {
            ctx.tag  = "semaphore";
            ctx.lock = xSemaphoreCreateBinary();
            /* 二值信号量创建时计数为 0，先 give 一次当作“锁是空的” */
            ( void ) xSemaphoreGive( ctx.lock );
        }
        else
        {
            ctx.tag  = "mutex";
            ctx.lock = xSemaphoreCreateMutex();
        }
        configASSERT( ctx.lock != NULL );

        BSP_LOG( "DIR", "===== ROUND %d: %s =====", round, ctx.tag );

        ret = xTaskCreate( prv_low_task, "low", WORKER_STACK_SIZE,
                           &ctx, LOW_TASK_PRIORITY, NULL );
        configASSERT( ret == pdPASS );
        ret = xTaskCreate( prv_high_task, "high", WORKER_STACK_SIZE,
                           &ctx, HIGH_TASK_PRIORITY, NULL );
        configASSERT( ret == pdPASS );
        ret = xTaskCreate( prv_mid_task, "mid", WORKER_STACK_SIZE,
                           &ctx, MID_TASK_PRIORITY, NULL );
        configASSERT( ret == pdPASS );

        /* 等这一轮全部跑完再进入下一轮（2 秒足够） */
        vTaskDelay( pdMS_TO_TICKS( ROUND_GAP_MS ) );
        vSemaphoreDelete( ctx.lock );
    }

    BSP_LOG( "DIR", "Done. Mutex makes HIGH wait much less. See docs/09." );

    for( ;; )
    {
        vTaskDelay( pdMS_TO_TICKS( 1000U ) );
    }
}
