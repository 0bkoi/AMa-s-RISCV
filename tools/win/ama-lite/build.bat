@echo off
rem Compile everything in exam\*.c  ->  out\app.elf / out\app.bin  (portable RISC-V gcc, no install)
rem Double-click: shows the result and waits for a key. Called from run.bat: no wait (NOPAUSE is set).
setlocal enabledelayedexpansion
set HERE=%~dp0
cd /d "%HERE%"
set PATH=%HERE%..\riscv-toolchain\bin;%PATH%
if not exist out md out
if exist out\app.bin del out\app.bin
set SRCS=
for %%F in (exam\*.c) do set SRCS=!SRCS! exam/%%~nxF
if "!SRCS!"=="" goto nosrc
echo ---- compiling:!SRCS! ----
riscv-none-elf-gcc -march=rv32i_zicsr -mabi=ilp32 -O2 -nostdlib -ffreestanding -fno-builtin -Wall -Wextra -msmall-data-limit=0 -mno-relax -ffunction-sections -fdata-sections -Wl,--gc-sections -Wl,--nmagic -Wl,--build-id=none -Isw/device -Isw/drivers -Isw/bsp -Iexam -DBOARD_EGO1 -T sw/link.ld sw/startup.S sw/drivers/uart.c sw/bsp/bsp.c !SRCS! "%HERE%..\riscv-toolchain\lib\gcc\riscv-none-elf\12.4.0\rv32i\ilp32\libgcc.a" -o out/app.elf
if errorlevel 1 goto fail
riscv-none-elf-objcopy -O binary out/app.elf out/app.bin
if not exist out\app.bin goto fail
riscv-none-elf-size out/app.elf
echo.
echo ================  BUILD OK  ================
echo (warnings above, if any, are not errors)
if not defined NOPAUSE pause
exit /b 0
:nosrc
echo No .c file found in the exam folder.
:fail
echo.
echo ================  BUILD FAILED  ================
echo Read the first error message above (file:line: error: ...).
if not defined NOPAUSE pause
exit /b 1
