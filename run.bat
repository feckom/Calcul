@echo off
rem Starts Calcul. Builds it first if the executable is missing.
rem Usage: run.bat [rebuild]

setlocal
cd /d "%~dp0"

if /i "%~1"=="rebuild" set "NEED_BUILD=1"
if not exist "build\Calcul.exe" set "NEED_BUILD=1"

if defined NEED_BUILD (
    call "%~dp0build.bat"
    if errorlevel 1 exit /b 1
)

start "" "%~dp0build\Calcul.exe"
endlocal
exit /b 0
