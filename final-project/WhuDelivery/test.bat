@echo off
setlocal
cd /d "%~dp0"
if not exist "checks" mkdir "checks"
if not exist "checks" goto fail
set "flags=-std=c++17 -O2 -Wall -Wextra -I. -finput-charset=UTF-8 -fexec-charset=UTF-8"
echo Building tests...
pushd checks
g++ %flags% -I.. -c ..\workspace.cpp ..\planner.cpp ..\history.cpp ..\maps.cpp ..\search.cpp
if errorlevel 1 (
  popd
  goto fail
)
popd
for %%i in (maps_tests history_tests workspace_tests experiment) do (
  g++ %flags% "tests\%%i.cpp" checks\workspace.o checks\planner.o checks\history.o checks\maps.o checks\search.o -o "checks\%%i.exe" 
  if errorlevel 1 goto fail
)
for %%i in (maps_tests history_tests workspace_tests) do (
  "checks\%%i.exe"
  if errorlevel 1 goto fail
)
set "out=checks\results-%RANDOM%-%RANDOM%.csv"
checks\experiment.exe "%out%"
if errorlevel 1 goto fail
echo All tests passed. New experimental data in %out%
if /i not "%~1"=="--batch" pause
exit /b 0
:fail
echo Tests failed. See messages above.
if /i not "%~1"=="--batch" pause
exit /b 1
