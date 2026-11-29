/*
 * app_tasks.c —— 动态 / 静态创建、heap_4、栈高水位
 * ---------------------------------------------------------------------------
 * FreeRTOS 自己管一块“内核堆”，xTaskCreate / xQueueCreate / pvPortMalloc
 * 都从这块堆里分配。模拟器用的是 heap_4.c：支持释放 + 相邻空闲块合并，
 * 所以反复创建/删除同样大小的对象不会产生碎片。
 *
 * 两种创建方式：
 *   动态 xTaskCreate()        内存由内核堆分配，运行期可删，用起来最方便
 *   静态 xTaskCreateStatic()  内存由你自己定义的全局变量提供，编译期就确定，
 *                            完全不碰堆，适合功能安全 / 不允许动态内存的产品
 *
 * uxTaskGetStackHighWaterMark()：任务历史上“剩余栈最少还剩多少”，
 * 数字越接近 0 越危险，是调栈大小的依据。
 */

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include <stdint.h>

#include "app_config.h"
#include "app_tasks.h"
#include "bsp_debug.h"

/* 静态任务的 TCB 和栈：必须是全局 / static 变量，不能是局部变量！
 * 因为任务在整个运行期都要用它们，局部变量函数一返回就失效了。 */
static StaticTask_t g_static_tcb;
static StackType_t  g_static_stack[ STATIC_TASK_STACK_WORDS ];

/* 打印当前堆情况，step 只是日志标签 */
static void prv_show_heap( const char * step )
{
    BSP_LOG( "HEAP", "%-22s free=%6u  min_ever_free=%6u",
             step,
             ( unsigned int ) xPortGetFreeHeapSize(),
             ( unsigned int ) xPortGetMinimumEverFreeHeapSize() );
}

/* 一个“一次性”的动态任务：打印一句话就删除自己 */
static void prv_temp_task( void * arg )
{
    ( void ) arg;
    BSP_LOG( "TEMP", "dynamic task alive, then I delete myself" );
    vTaskDelete( NULL );
}

void StaticTask( void * arg )
{
    uint32_t n = 0U;

    ( void ) arg;

    for( ;; )
    {
        n++;
        BSP_LOG( "STATIC", "alive #%lu (my stack is a global array, not heap)",
                 ( unsigned long ) n );
        vTaskDelay( pdMS_TO_TICKS( 1000U ) );
    }
}

void MemTask( void * arg )
{
    QueueHandle_t queue;
    TaskHandle_t  tmp;              /* 动态临时任务的句柄（用完即失效） */
    TaskHandle_t  static_handle;    /* 静态任务一直活着，句柄长期有效 */
    void *        block;
    size_t        before;
    uint32_t      i;

    ( void ) arg;

    prv_show_heap( "start" );

    /* --- 1. 动态创建一个队列 --------------------------------------------- */
    queue = xQueueCreate( 8U, sizeof( uint32_t ) );
    configASSERT( queue != NULL );
    prv_show_heap( "after queue create" );
    vQueueDelete( queue );
    prv_show_heap( "after queue delete" );
    vTaskDelay( pdMS_TO_TICKS( STEP_GAP_MS ) );

    /* --- 2. 用 pvPortMalloc / vPortFree 手动申请一块内存 ------------------- */
    block = pvPortMalloc( 512U );
    configASSERT( block != NULL );
    prv_show_heap( "after malloc 512B" );
    vPortFree( block );
    prv_show_heap( "after free" );
    vTaskDelay( pdMS_TO_TICKS( STEP_GAP_MS ) );

    /* --- 3. 静态创建任务：堆应该一点都不变 --------------------------------- */
    before = xPortGetFreeHeapSize();
    static_handle = xTaskCreateStatic( StaticTask, "static", STATIC_TASK_STACK_WORDS,
                                       NULL, ( tskIDLE_PRIORITY + 2 ),
                                       g_static_stack, &g_static_tcb );
    configASSERT( static_handle != NULL );
    BSP_LOG( "HEAP", "static task cost from heap = %u bytes (should be 0)",
             ( unsigned int ) ( before - xPortGetFreeHeapSize() ) );
    prv_show_heap( "after static task" );
    vTaskDelay( pdMS_TO_TICKS( STEP_GAP_MS ) );

    /* --- 4. 反复创建 / 删除动态任务：heap_4 会合并空闲块，堆不会越用越少 --- */
    before = xPortGetFreeHeapSize();
    for( i = 0U; i < 5U; i++ )
    {
        configASSERT( xTaskCreate( prv_temp_task, "temp", DYNAMIC_TASK_STACK_WORDS,
                                   NULL, ( tskIDLE_PRIORITY + 2 ), &tmp ) == pdPASS );
        vTaskDelay( pdMS_TO_TICKS( 50U ) );   /* 让 temp 有机会跑起来并删除自己 */
    }
    BSP_LOG( "HEAP", "after 5 create/delete cycles: heap delta = %ld bytes",
             ( long ) ( ( int32_t ) before - ( int32_t ) xPortGetFreeHeapSize() ) );
    prv_show_heap( "after create/delete" );

    /* --- 5. 栈高水位：数值越小说明栈越接近用满 ---------------------------- */
    BSP_LOG( "STACK", "my high water mark = %u words (never used more than the rest)",
             ( unsigned int ) uxTaskGetStackHighWaterMark( NULL ) );
    BSP_LOG( "STACK", "static task high water mark = %u words",
             ( unsigned int ) uxTaskGetStackHighWaterMark( static_handle ) );

    BSP_LOG( "MEM", "Done. See docs/13 for heap_1 ~ heap_5 comparison." );

    for( ;; )
    {
        vTaskDelay( pdMS_TO_TICKS( 1000U ) );
    }
}
