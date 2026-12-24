@echo off
setlocal
cd /d "%~dp0"
where g++ >nul 2>&1
if errorlevel 1 (
  echo Install MinGW-w64 g++ and add its bin directory to PATH.
  goto fail
)
echo Building WhuDelivery.exe - close any running copy first.
g++ -std=c++17 -O2 -Wall -Wextra -static -municode -mwindows -finput-charset=UTF-8 -fexec-charset=UTF-8 app.cpp view.cpp workspace.cpp planner.cpp history.cpp maps.cpp search.cpp -lgdiplus -lgdi32 -o WhuDelivery.exe
if errorlevel 1 goto fail
echo Build OK.
if /i "%~1"=="--build-only" exit /b 0
start "" WhuDelivery.exe
exit /b 0
:fail
echo Build failed. See messages above.
if /i not "%~1"=="--build-only" pause
exit /b 1
