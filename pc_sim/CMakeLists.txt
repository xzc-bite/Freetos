# ============================================================================
#  FreeRTOS PC 模拟器 —— CMake 构建脚本
# ----------------------------------------------------------------------------
#  用法（在 pc_sim 目录下）：
#      cmake -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug -B build
#      cmake --build build
#  生成的可执行文件在 pc_sim/bin/ 目录下。
#
#  脚本会自动扫描 ../code/ 下所有含有 app_start.c 的目录，
#  每个目录生成一个独立的可执行文件，不需要每加一个实验就改这个文件。
# ============================================================================

cmake_minimum_required( VERSION 3.10 )
project( freertos_pc_sim C )

set( CMAKE_C_STANDARD 99 )
set( CMAKE_C_STANDARD_REQUIRED ON )
set( CMAKE_C_EXTENSIONS ON )

if( NOT CMAKE_BUILD_TYPE )
    set( CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE )
endif()

set( SIM_DIR    ${CMAKE_CURRENT_SOURCE_DIR} )
set( REPO_ROOT  ${CMAKE_CURRENT_SOURCE_DIR}/.. )
set( KERNEL     ${SIM_DIR}/FreeRTOS-Kernel )

# ----- 给自己的代码开启较严格的警告；第三方内核代码不显示警告 -----------------
if( CMAKE_C_COMPILER_ID MATCHES "GNU|Clang" )
    add_compile_options( -Wall -Wextra -Wno-unused-parameter )
endif()

# ----------------------------------------------------------------------------
# 1. FreeRTOS 内核 + 官方 Windows 移植层 + heap_4 内存管理
# ----------------------------------------------------------------------------
add_library( freertos_kernel STATIC
    ${KERNEL}/tasks.c
    ${KERNEL}/queue.c
    ${KERNEL}/list.c
    ${KERNEL}/timers.c
    ${KERNEL}/event_groups.c
    ${KERNEL}/stream_buffer.c
    ${KERNEL}/portable/MemMang/heap_4.c
    ${KERNEL}/portable/MSVC-MingW/port.c )

target_include_directories( freertos_kernel PUBLIC
    ${SIM_DIR}
    ${KERNEL}/include
    ${KERNEL}/portable/MSVC-MingW )

if( CMAKE_C_COMPILER_ID MATCHES "GNU|Clang" )
    target_compile_options( freertos_kernel PRIVATE -w )
endif()

# ----------------------------------------------------------------------------
# 2. 模拟器基础设施：模拟主板 + 模拟外设（LED/按键/串口 的 PC 实现）
# ----------------------------------------------------------------------------
add_library( sim_core STATIC
    sim_core.c
    sim_bsp/bsp_led.c
    sim_bsp/bsp_key.c
    sim_bsp/bsp_debug.c
    sim_bsp/bsp_uart.c
    sim_bsp/bsp_irq_timer.c )

target_include_directories( sim_core PUBLIC ${REPO_ROOT}/code/common )
target_link_libraries( sim_core PUBLIC freertos_kernel )

# 官方移植层用到 Windows 多媒体定时器（timeGetDevCaps / timeBeginPeriod）
if( WIN32 )
    target_link_libraries( sim_core PUBLIC winmm )
endif()

# ----------------------------------------------------------------------------
# 3. 自动发现并编译所有实验（含有 app_start.c 的目录 = 一个实验）
# ----------------------------------------------------------------------------
file( GLOB_RECURSE APP_START_FILES RELATIVE ${REPO_ROOT}/code ${REPO_ROOT}/code/*/app_start.c )
list( SORT APP_START_FILES )

set( ALL_TARGETS "" )
foreach( f ${APP_START_FILES} )
    get_filename_component( exp_dir ${f} DIRECTORY )
    string( REPLACE "/" "_" target_name ${exp_dir} )

    file( GLOB exp_sources ${REPO_ROOT}/code/${exp_dir}/*.c )
    add_executable( ${target_name} ${exp_sources} ${SIM_DIR}/sim_main.c )
    target_link_libraries( ${target_name} PRIVATE sim_core )
    set_target_properties( ${target_name} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${SIM_DIR}/bin
        VS_DEBUGGER_WORKING_DIRECTORY ${SIM_DIR}/bin )
    list( APPEND ALL_TARGETS ${target_name} )
endforeach()

message( STATUS "Found ${ALL_TARGETS} " )
message( STATUS "Executables will be written to ${SIM_DIR}/bin" )
