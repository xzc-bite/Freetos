@echo off
rem ============================================================================
rem  FreeRTOS PC Simulator - one-click build  (Windows + MinGW-w64 gcc)
rem ----------------------------------------------------------------------------
rem  Usage:
rem      build.bat           build every example into  pc_sim\bin
rem      build.bat clean     remove build outputs
rem
rem  Double-click this file in Explorer, or run it from a Command Prompt.
rem  (If you only have CMake, see pc_sim\README.md for the CMake way.)
rem ============================================================================
setlocal
cd /d "%~dp0"

if /i "%~1"=="clean" (
    if exist build rmdir /s /q build
    if exist bin rmdir /s /q bin
    echo [build.bat] cleaned.
    exit /b 0
)

where gcc >nul 2>nul
if errorlevel 1 (
    echo [build.bat] ERROR: gcc was not found in PATH.
    echo [build.bat]        Please install MinGW-w64 first. See pc_sim\README.md
    exit /b 1
)

if not exist build mkdir build
if not exist bin mkdir bin

set "CC=gcc"
set "KERNEL_INC=-I. -IFreeRTOS-Kernel\include -IFreeRTOS-Kernel\portable\MSVC-MingW -I..\code\common"
set "APP_CFLAGS=-std=gnu99 -O0 -g -Wall -Wextra -Wno-unused-parameter %KERNEL_INC%"

echo [build.bat] [1/3] compiling FreeRTOS kernel ...
for %%F in (tasks queue list timers event_groups stream_buffer) do (
    %CC% -std=gnu99 -O0 -g -w %KERNEL_INC% -c FreeRTOS-Kernel\%%F.c -o build\k_%%F.o || exit /b 1
)
%CC% -std=gnu99 -O0 -g -w %KERNEL_INC% -c FreeRTOS-Kernel\portable\MemMang\heap_4.c -o build\k_heap_4.o || exit /b 1
%CC% -std=gnu99 -O0 -g -w %KERNEL_INC% -c FreeRTOS-Kernel\portable\MSVC-MingW\port.c -o build\k_port.o || exit /b 1

echo [build.bat] [2/3] compiling simulator core ...
for %%F in (sim_core.c sim_bsp\bsp_led.c sim_bsp\bsp_key.c sim_bsp\bsp_debug.c sim_bsp\bsp_uart.c sim_bsp\bsp_irq_timer.c sim_main.c) do (
    %CC% %APP_CFLAGS% -c %%F -o build\s_%%~nF.o || exit /b 1
)

echo [build.bat] [3/3] compiling examples ...
set /a COUNT=0
for /d %%D in ("%CD%\..\code\*") do (
    if exist "%%~D\app_start.c" (
        call :build_one "%%~D"
        if errorlevel 1 exit /b 1
    )
    for /d %%S in ("%%~D\*") do (
        if exist "%%~S\app_start.c" (
            call :build_one "%%~S"
            if errorlevel 1 exit /b 1
        )
    )
)

echo.
echo [build.bat] done: %COUNT% example(s) built into pc_sim\bin
echo [build.bat] run them with:  bin\02_hello.exe
exit /b 0

rem ----------------------------------------------------------------------------
rem :build_one  <experiment directory>
rem ----------------------------------------------------------------------------
:build_one
set "EXPDIR=%~1"
set "PARENT="
for %%P in ("%~dp1.") do set "PARENT=%%~nxP"
if /i "%PARENT%"=="code" (
    set "NAME=%~nx1"
) else (
    set "NAME=%PARENT%_%~nx1"
)
del /q build\e_*.o >nul 2>nul
for %%F in ("%EXPDIR%\*.c") do (
    %CC% %APP_CFLAGS% -c "%%F" -o "build\e_%%~nF.o" || exit /b 1
)
%CC% build\e_*.o build\s_*.o build\k_*.o -o "bin\%NAME%.exe" -lwinmm || exit /b 1
echo   [ok] %NAME%
set /a COUNT+=1
exit /b 0
