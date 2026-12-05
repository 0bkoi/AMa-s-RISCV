@echo off
rem Self test of the portable RISC-V compiler. Works in %TEMP% so the USB stick is never written.
setlocal
set HERE=%~dp0
set TC=%HERE%..\riscv-toolchain
set PATH=%TC%\bin;%PATH%
set W=%TEMP%\riscv-selftest
if exist "%W%" rd /s /q "%W%"
md "%W%"
copy /y "%HERE%test.c" "%W%\" >nul
copy /y "%HERE%link.ld" "%W%\" >nul
cd /d "%W%"
if not exist test.c goto failcopy
echo [1/3] compiler runs?
riscv-none-elf-gcc --version > v.txt 2>&1
type v.txt
findstr /c:"12.4.0" v.txt >nul
if errorlevel 1 goto fail1
echo       OK
echo [2/3] compile + link (same flags as ama)
riscv-none-elf-gcc -march=rv32i_zicsr -mabi=ilp32 -O2 -nostdlib -ffreestanding -fno-builtin -msmall-data-limit=0 -mno-relax -ffunction-sections -fdata-sections -Wl,--gc-sections -Wl,--nmagic -Wl,--build-id=none -T link.ld test.c "%TC%\lib\gcc\riscv-none-elf\12.4.0\rv32i\ilp32\libgcc.a" -o test.elf > build.txt 2>&1
type build.txt
if not exist test.elf goto fail2
echo       OK
echo [3/3] make .bin
riscv-none-elf-objcopy -O binary test.elf test.bin
if not exist test.bin goto fail3
for %%F in (test.bin) do echo       OK  test.bin = %%~zF bytes
echo.
echo ALL OK - the portable compiler works on this PC.  (work folder: %W%)
goto end
:failcopy
echo FAILED: cannot copy the test files.
goto end
:fail1
echo       FAILED: compiler does not start.  (missing api-ms-win-crt-*.dll => needs Windows update KB2999226)
goto end
:fail2
echo       FAILED at compile/link, see messages above.
goto end
:fail3
echo       FAILED at objcopy.
:end
echo.
pause
