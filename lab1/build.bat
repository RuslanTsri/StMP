@echo off
setlocal
cd /d "%~dp0"
if not defined MINGW_BIN set "MINGW_BIN=E:\msys64\ucrt64\bin"
set "PATH=%MINGW_BIN%;%PATH%"
where g++.exe >nul 2>&1
if errorlevel 1 (
  echo GCC was not found. Set MINGW_BIN to the UCRT64 bin directory.
  exit /b 1
)
g++.exe -std=c++17 -Wall -Wextra src\Generator.cpp -o Generator.exe
if errorlevel 1 exit /b 1
g++.exe -std=c++17 -Wall -Wextra src\SorterBubble.cpp -o SorterBubble.exe
if errorlevel 1 exit /b 1
g++.exe -std=c++17 -Wall -Wextra src\SorterSelection.cpp -o SorterSelection.exe
if errorlevel 1 exit /b 1
g++.exe -std=c++17 -Wall -Wextra -mwindows src\Visualizer.cpp -o Visualizer.exe -luser32 -lgdi32
if errorlevel 1 exit /b 1
echo Build completed.
endlocal
exit /b 0
REM End of file: build.bat
