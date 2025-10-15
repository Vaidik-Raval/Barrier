@echo off
REM Quick start script for Barrier on Windows

echo === Barrier Quick Start Script ===
echo.

REM Check for CMake
where cmake >nul 2>nul
if %ERRORLEVEL% NEQ 0 (
    echo Error: CMake not found. Please install CMake 3.20 or higher.
    exit /b 1
)

echo Step 1: Creating build directory...
if not exist build mkdir build
cd build

echo.
echo Step 2: Configuring with CMake...
echo Please ensure LLVM_DIR is set to your LLVM installation
echo Example: -DLLVM_DIR="C:\LLVM\lib\cmake\llvm"
echo.

set /p LLVM_PATH="Enter LLVM CMake directory (or press Enter for C:\LLVM\lib\cmake\llvm): "
if "%LLVM_PATH%"=="" set LLVM_PATH=C:\LLVM\lib\cmake\llvm

cmake .. -G "Visual Studio 17 2022" -A x64 -DLLVM_DIR="%LLVM_PATH%"
if %ERRORLEVEL% NEQ 0 (
    echo Error: CMake configuration failed. Please check LLVM_DIR path.
    exit /b 1
)

echo.
echo Step 3: Building Barrier...
cmake --build . --config Release

echo.
echo === Build Complete! ===
echo.
echo Barrier executable: %CD%\tools\barrier\Release\barrier.exe
echo.
echo Quick test:
echo   1. Create a simple C++ file
echo   2. Compile to LLVM IR: clang++ -emit-llvm -c yourfile.cpp -o yourfile.bc
echo   3. Protect: barrier.exe yourfile.bc -o protected.bc --all-protections
echo   4. Compile: clang++ protected.bc -o protected_program.exe
echo.
echo For more information, see docs\USAGE.md
echo.

pause
