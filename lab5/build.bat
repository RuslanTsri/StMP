@echo off
setlocal
cd /d "%~dp0"
if not defined MINGW_BIN set "MINGW_BIN=E:\msys64\ucrt64\bin"
set "PATH=%MINGW_BIN%;%PATH%"
where g++.exe >nul 2>&1 || (echo GCC not found. Set MINGW_BIN.& exit /b 1)
if not exist Interface mkdir Interface
if not exist Compute mkdir Compute
if not exist MainApp mkdir MainApp
g++.exe -std=c++17 -Wall -Wextra -DINTERFACE_EXPORTS -shared Interface\Interface.cpp -o Interface\Interface.dll -Wl,--out-implib,Interface\libInterface.dll.a
if errorlevel 1 exit /b 1
g++.exe -std=c++17 -Wall -Wextra -DCOMPUTE_EXPORTS -shared Compute\Compute.cpp -o Compute\Compute.dll -Wl,--out-implib,Compute\libCompute.dll.a
if errorlevel 1 exit /b 1
g++.exe -std=c++17 -Wall -Wextra MainApp\main.cpp -o MainApp\MainApp.exe -IInterface -LInterface -lInterface -lpsapi
if errorlevel 1 exit /b 1
copy /Y Interface\Interface.dll MainApp\Interface.dll >nul
copy /Y Compute\Compute.dll MainApp\Compute.dll >nul
echo Build completed. Run from this directory: MainApp\MainApp.exe --run results\benchmark.csv
endlocal
exit /b 0
REM End of file: build.bat
