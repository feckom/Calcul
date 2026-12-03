@echo off
rem Builds Calcul (Release, MSVC + Ninja) and runs the core unit tests.
rem Usage: build.bat [clean]

setlocal
cd /d "%~dp0"

if /i "%~1"=="clean" (
    echo Removing build directory...
    if exist build rmdir /s /q build
)

rem Locate Visual Studio (2022 or newer) through vswhere.
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "VCVARS="
if exist "%VSWHERE%" (
    for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
        if exist "%%i\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%%i\VC\Auxiliary\Build\vcvars64.bat"
    )
)
if not defined VCVARS (
    echo [ERROR] Visual Studio with the C++ tools was not found.
    echo         Install "Desktop development with C++" or edit build.bat.
    exit /b 1
)

call "%VCVARS%" >nul
if %errorlevel% neq 0 (
    echo [ERROR] Could not initialise the MSVC environment.
    exit /b 1
)

rem Checked after vcvars: Visual Studio bundles its own CMake and Ninja.
where ninja >nul 2>&1
if errorlevel 1 (
    echo [ERROR] ninja was not found on PATH.
    exit /b 1
)
where cmake >nul 2>&1
if errorlevel 1 (
    echo [ERROR] cmake was not found on PATH.
    exit /b 1
)

echo === Configure ===
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=cl
if %errorlevel% neq 0 exit /b 1

echo === Build ===
cmake --build build
if %errorlevel% neq 0 (
    echo [ERROR] Build failed.
    exit /b 1
)

echo === Test ===
ctest --test-dir build --output-on-failure
if %errorlevel% neq 0 (
    echo [ERROR] Tests failed.
    exit /b 1
)

echo.
echo Build OK: %~dp0build\Calcul.exe
endlocal
exit /b 0
