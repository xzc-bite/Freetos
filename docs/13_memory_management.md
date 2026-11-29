# 第 13 章 · 内存管理：heap_1 ~ heap_5 与栈

> 一句话：FreeRTOS 自己管一块「内核堆」，任务、队列、信号量都从这里分；先搞清动态和静态创建的区别。

## 本章你将学到

- `configTOTAL_HEAP_SIZE`、五种 heap 实现的区别；
- `xTaskCreate` vs `xTaskCreateStatic`；
- `pvPortMalloc` / `vPortFree` 与内存碎片；
- `xPortGetFreeHeapSize()`、`xPortGetMinimumEverFreeHeapSize()`；
- 栈溢出与 `uxTaskGetStackHighWaterMark()`；
- `configKERNEL_PROVIDED_STATIC_MEMORY` 是什么。

---

## 1. 内核堆与五种 heap 实现

`xTaskCreate()`、`xQueueCreate()`、`xSemaphoreCreateMutex()` 都从一块静态数组（`configTOTAL_HEAP_SIZE` 指定大小）里分配内存。选哪种分配算法，由你往工程里加哪个 `heap_x.c` 决定：

| 文件 | 能否释放 | 碎片 | 适用场景 |
| --- | --- | --- | --- |
| `heap_1.c` | ❌ | 无 | 只创建、永不删除；最省代码，安全等级高的产品 |
| `heap_2.c` | ✅ | **有**（不合并相邻空闲块） | 已不推荐，被 heap_4 取代 |
| `heap_3.c` | ✅ | 取决于 libc | 包装标准 `malloc/free`，需要线程安全支持 |
| `heap_4.c` | ✅ | **很少**（会合并相邻空闲块） | ✅ **最常用**，本教程就用它 |
| `heap_5.c` | ✅ | 很少 | 同 heap_4，但可以把堆分散在多块不连续的 RAM（如 STM32 的 CCM + SRAM） |

> 本仓库 `pc_sim/CMakeLists.txt` 与 `build.bat` 都明确链接了 `portable/MemMang/heap_4.c`。换成别的只需改一处。

**经验**：反复创建/删除同类对象时，heap_4 会把相邻的空闲块合并，堆不会越用越少；但如果交替分配不同大小的块并随机释放，仍可能产生碎片。对可靠性要求高的产品，倾向于**启动时一次性静态创建好所有对象，运行期不再分配**。

---

## 2. 动态创建 vs 静态创建

```c
/* 动态：内存从内核堆里分，最方便 */
xTaskCreate( Task, "t", 256, NULL, 2, &handle );

/* 静态：内存由你自己提供，完全不碰堆 */
static StaticTask_t  tcb;
static StackType_t   stack[ 256 ];

handle = xTaskCreateStatic( Task, "t", 256, NULL, 2, stack, &tcb );
```

| | 动态 | 静态 |
| --- | --- | --- |
| 内存来源 | 内核堆 | 你定义的全局变量 |
| 编译期能否确定内存用量 | 否 | ✅ 是 |
| 运行期能否删除 | ✅ | 可以删任务，但内存不还给堆 |
| 分配失败风险 | 有（要检查返回值） | 无 |
| 适用 | 一般项目、教学 | 功能安全、不允许动态内存、堆很小的 MCU |

三个静态创建最常见的坑：

1. `StaticTask_t` 和栈数组**必须全局/static**，不能是局部变量（函数一返回就失效）；
2. 栈深单位仍是「字」；
3. 打开 `configSUPPORT_STATIC_ALLOCATION = 1` 后，内核还会要求提供 `vApplicationGetIdleTaskMemory()` 和 `vApplicationGetTimerTaskMemory()` 给空闲任务/守护任务。FreeRTOS V11 起可以用 `configKERNEL_PROVIDED_STATIC_MEMORY = 1` 让内核自带这两个实现——本教程的 PC 配置就是这么做的（见 `pc_sim/FreeRTOSConfig.h`）。

---

## 3. 查看堆和栈

| API | 作用 |
| --- | --- |
| `xPortGetFreeHeapSize()` | 当前还剩多少字节 |
| `xPortGetMinimumEverFreeHeapSize()` | 历史上最低剩余量（**调堆大小的依据**） |
| `uxTaskGetStackHighWaterMark( h )` | 任务历史上「剩余栈最少还有多少字」 |
| `pvPortMalloc( n )` / `vPortFree( p )` | 手动申请/释放内核堆 |
| `vApplicationMallocFailedHook()` | 堆分配失败时的钩子 |
| `vApplicationStackOverflowHook()` | 栈溢出钩子（需 `configCHECK_FOR_STACK_OVERFLOW > 0`） |

**栈大小怎么定**：先用较大的栈跑一遍完整场景，再看 `uxTaskGetStackHighWaterMark()`，把栈缩到「剩余量还有 20%~30%」即可。注意打印函数、浮点格式化会吃掉不少栈，测试时要覆盖这些路径。

> PC 模拟器的每个任务是独立的 Windows 线程，栈由操作系统管理，所以 `configCHECK_FOR_STACK_OVERFLOW = 0`；在 STM32 上务必打开它（设 2）。

---

## 4. 动手跑一跑：`code/13_memory_heap`

```
cd pc_sim && build.bat && cd bin && 13_memory_heap.exe
```

`MemTask` 分五步打印堆变化：

```
[     2 ms][HEAP] start                  free=4193024  min_ever_free=4193024
[     2 ms][HEAP] after queue create     free=4192896  min_ever_free=4192896
[     2 ms][HEAP] after queue delete     free=4193024  min_ever_free=4192896
[   402 ms][HEAP] after malloc 512B      free=4192512  ...
[   402 ms][HEAP] after free             free=4193024  ...
[   802 ms][HEAP] static task cost from heap = 0 bytes (should be 0)
[  1452 ms][HEAP] after 5 create/delete cycles: heap delta = 0 bytes
[  1452 ms][STACK] my high water mark = 253 words
```

**三个结论**：

1. 队列/动态任务确实会占堆，删除后 heap_4 会还回来；
2. `min_ever_free` 只减不增，记录的是「最危险的时刻」；
3. 静态创建任务**堆一点没变**，反复创建/删除同类动态任务也不会造成堆泄漏。

---

## 5. 堆不够时怎么办

`vTaskStartScheduler()` 意外返回、`xTaskCreate()` 返回 `errCOULD_NOT_ALLOCATE_REQUIRED_MEMORY`、`configASSERT` 失败——八成都是堆不够。

排查顺序：

1. 看 `xPortGetMinimumEverFreeHeapSize()`，确认是不是真的见底；
2. 调大 `configTOTAL_HEAP_SIZE`（注意 MCU 的 RAM 总量与 `.bss` 占用）；
3. 减少 `configMINIMAL_STACK_SIZE` 或各任务栈；
4. 减少队列长度 / 定时器命令队列长度；
5. 打开 `configUSE_MALLOC_FAILED_HOOK`，失败时点亮 LED 而不是静默；
6. 考虑改成静态创建。

---

## 6. 常见误区

| 误区 | 正解 |
| --- | --- |
| 栈深写成字节数 | 单位是「字」，STM32 上 1 字 = 4 字节 |
| 静态任务的栈用局部变量 | 必须全局/static |
| 以为 `vTaskDelete` 会把静态内存还回堆 | 不会，静态内存始终被占用 |
| 在 ISR 里 `pvPortMalloc` | 不是中断安全的；改静态分配或预分配池 |
| 频繁 `malloc/free` 不同大小 | 会产生碎片；用内存池或固定大小块 |
| `xPortGetFreeHeapSize()` 够了就万事大吉 | 要看 `MinimumEverFree`，峰值才决定会不会崩 |
| 开了静态分配却忘了补两个回调 | 链接报 `undefined reference to vApplicationGetIdleTaskMemory`，见第 2 节 |
| 只看 HighWaterMark 一次 | 要覆盖最坏路径（日志、浮点、深调用）再取值 |

---

## 7. 练习

1. 把 `code/13_memory_heap` 的队列长度改成 100，观察 `free` 少了多少字节，推算每个元素占多少。
2. 把 `heap_4.c` 换成 `heap_1.c`（改 `CMakeLists.txt` 和 `build.bat`），看看删除队列后堆还能不能回来。
3. 静态创建任务时故意把 `g_static_stack` 改成局部变量，编译运行，观察现象。
4. 在 `MemTask` 里加一个递归函数，让栈消耗变大，再看 HighWaterMark。
5. 把 `configTOTAL_HEAP_SIZE` 调小到 8KB，重新编译运行，观察 `configASSERT` 在哪里失败。
6. 思考：为什么功能安全标准（如 IEC 61508）常常禁止运行期动态内存分配？

---

**小结**：默认用 heap_4 + 动态创建；产品化时倾向启动期一次性静态创建。用 `MinimumEverFree` 定堆，用 `HighWaterMark` 定栈。

[上一章：软件定时器](12_software_timers.md) · [下一章：优先级与同步设计](14_priority_and_sync_design.md)
