@echo off
setlocal
cd /d "%~dp0"
if not defined MINGW_BIN set "MINGW_BIN=E:\msys64\ucrt64\bin"
set "PATH=%MINGW_BIN%;%PATH%"
where g++.exe >nul 2>&1 || (echo GCC not found. Set MINGW_BIN.& exit /b 1)
g++.exe -std=c++17 -Wall -Wextra src\main.cpp src\DiskInfo.cpp src\MemoryInfo.cpp src\UserInfo.cpp src\Watcher.cpp src\utils.cpp -o DiskInfo.exe -lkernel32 -ladvapi32
if errorlevel 1 exit /b 1
echo Build completed: DiskInfo.exe
endlocal
exit /b 0
REM End of file: build.bat
