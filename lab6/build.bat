@echo off
setlocal
cd /d "%~dp0"
if not defined MINGW_BIN set "MINGW_BIN=E:\msys64\ucrt64\bin"
set "PATH=%MINGW_BIN%;%PATH%"
where gcc.exe >nul 2>&1 || (echo GCC not found. Set MINGW_BIN.& exit /b 1)
gcc.exe -std=c11 -Wall -Wextra -O2 src\sniffer.c -o sniffer.exe -lws2_32 -liphlpapi
if errorlevel 1 exit /b 1
echo Build completed: sniffer.exe
endlocal
exit /b 0
REM End of file: build.bat
