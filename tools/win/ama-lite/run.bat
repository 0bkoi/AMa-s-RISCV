@echo off
rem build + download + show serial output.   Usage: run.bat [COMx]
setlocal
set HERE=%~dp0
set NOPAUSE=1
cd /d "%HERE%"
call build.bat
if errorlevel 1 goto failed
echo.
"%HERE%..\python38\python.exe" download.py out\app.bin %1
echo.
echo ---- finished (exit code %errorlevel%) ----
goto end
:failed
echo.
echo Not downloading: the build failed (see messages above).
:end
pause
