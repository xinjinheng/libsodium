@echo off
setlocal enabledelayedexpansion

REM Build script for libsodium error handling framework (Autotools for Windows)

REM Colors for output
set "RED=[91m"
set "GREEN=[92m"
set "YELLOW=[93m"
set "NC=[0m"

REM Configuration
set "BUILD_DIR=build-autotools"
set "SOURCE_DIR=."
set "INSTALL_DIR=install-autotools"

REM Options
set "ENABLE_ERROR_HANDLING=yes"
set "ENABLE_NULL_POINTER_PROTECTION=yes"
set "ENABLE_MEMORY_PROTECTION=yes"
set "ENABLE_NETWORK_PROTECTION=yes"
set "ENABLE_STACK_TRACE=no"
set "ENABLE_ASM=yes"
set "ENABLE_SSP=yes"

REM Print header
echo %GREEN%libsodium Error Handling Framework Build Script (Autotools for Windows)%NC%
echo =============================================================
echo.

REM Check for MSYS2 environment
if not defined MSYSTEM (
    echo %RED%Error: This script must be run in an MSYS2 environment%NC%
    echo Please install MSYS2 from https://www.msys2.org/ and run this script in an MSYS2 shell
    pause
    exit /b 1
)

REM Check for autotools
where autoreconf >nul 2>&1
if %errorlevel% neq 0 (
    echo %RED%Error: autoreconf is not installed%NC%
    echo Please install autotools: pacman -S autoconf automake libtool
    pause
    exit /b 1
)

where automake >nul 2>&1
if %errorlevel% neq 0 (
    echo %RED%Error: automake is not installed%NC%
    echo Please install autotools: pacman -S autoconf automake libtool
    pause
    exit /b 1
)

where autoconf >nul 2>&1
if %errorlevel% neq 0 (
    echo %RED%Error: autoconf is not installed%NC%
    echo Please install autotools: pacman -S autoconf automake libtool
    pause
    exit /b 1
)

REM Check for make
where make >nul 2>&1
if %errorlevel% neq 0 (
    echo %RED%Error: make is not installed%NC%
    echo Please install make: pacman -S make
    pause
    exit /b 1
)

REM Clean previous build
echo %YELLOW%Cleaning previous build...%NC%
rm -rf "%BUILD_DIR%" "%INSTALL_DIR%" "config.log" "config.status" "Makefile"
rm -rf "src/libsodium/config.log" "src/libsodium/config.status" "src/libsodium/Makefile"

REM Run autoreconf
echo %YELLOW%Running autoreconf...%NC%
autoreconf -i

REM Create build directory
echo %YELLOW%Creating build directory...%NC%
mkdir -p "%BUILD_DIR%"
cd "%BUILD_DIR%"

REM Run configure
echo %YELLOW%Configuring with autotools...%NC%
../configure ^
    --prefix="%SOURCE_DIR%/%INSTALL_DIR%" ^
    --enable-error-handling=%ENABLE_ERROR_HANDLING% ^
    --enable-null-pointer-protection=%ENABLE_NULL_POINTER_PROTECTION% ^
    --enable-memory-protection=%ENABLE_MEMORY_PROTECTION% ^
    --enable-network-protection=%ENABLE_NETWORK_PROTECTION% ^
    --enable-stack-trace=%ENABLE_STACK_TRACE% ^
    --enable-asm=%ENABLE_ASM% ^
    --enable-ssp=%ENABLE_SSP% ^
    CFLAGS="-O2 -g -Wall -Wextra -Wpedantic"

if %errorlevel% neq 0 (
    echo %RED%Error: configure failed%NC%
    pause
    exit /b 1
)

REM Build
echo %YELLOW%Building libsodium...%NC%
make -j%NUMBER_OF_PROCESSORS%

if %errorlevel% neq 0 (
    echo %RED%Error: build failed%NC%
    pause
    exit /b 1
)

REM Install
echo %YELLOW%Installing libsodium...%NC%
make install

if %errorlevel% neq 0 (
    echo %RED%Error: install failed%NC%
    pause
    exit /b 1
)

REM Build examples
echo %YELLOW%Building examples...%NC%
cd "%SOURCE_DIR%"
mkdir -p "%BUILD_DIR%/examples"
cd "%BUILD_DIR%/examples"

cmake "%SOURCE_DIR%/examples" ^
    -DCMAKE_BUILD_TYPE=Debug ^
    -DCMAKE_PREFIX_PATH="%SOURCE_DIR%/%INSTALL_DIR%"

if %errorlevel% neq 0 (
    echo %RED%Error: cmake for examples failed%NC%
    pause
    exit /b 1
)

make -j%NUMBER_OF_PROCESSORS%

if %errorlevel% neq 0 (
    echo %RED%Error: build examples failed%NC%
    pause
    exit /b 1
)

REM Run tests
echo %YELLOW%Running tests...%NC%
cd "%SOURCE_DIR%/%BUILD_DIR%"

REM Run unit tests
echo %GREEN%
Running unit tests...%NC%
make check TESTS=error_handling_test VERBOSE=1

if %errorlevel% neq 0 (
    echo %RED%Error: unit tests failed%NC%
    pause
    exit /b 1
)

REM Run fuzz tests (optional, can be time-consuming)
set /p "RUN_FUZZ=Run fuzz tests? (y/N): "
if /i "!RUN_FUZZ!" equ "y" (
    echo %GREEN%Running fuzz tests...%NC%
    make check TESTS=error_handling_fuzz_test VERBOSE=1
    
    if %errorlevel% neq 0 (
        echo %RED%Error: fuzz tests failed%NC%
        pause
        exit /b 1
    )
)

REM Run example
echo %YELLOW%
Running example...%NC%
./examples/error_handling_example

if %errorlevel% neq 0 (
    echo %RED%Error: example failed%NC%
    pause
    exit /b 1
)

REM Print summary
echo.
echo %GREEN%=============================================================%NC%
echo %GREEN%Build completed successfully!%NC%
echo %GREEN%=============================================================%NC%
echo %YELLOW%Build directory:%NC% %SOURCE_DIR%/%BUILD_DIR%
echo %YELLOW%Install directory:%NC% %SOURCE_DIR%/%INSTALL_DIR%
echo %YELLOW%Examples directory:%NC% %SOURCE_DIR%/%BUILD_DIR%/examples
echo %YELLOW%Tests directory:%NC% %SOURCE_DIR%/%BUILD_DIR%/test/default
echo.
echo %GREEN%To run tests again:%NC%
echo   cd %SOURCE_DIR%/%BUILD_DIR%
echo   make check TESTS=error_handling_test VERBOSE=1
echo.
echo %GREEN%To run fuzz tests again:%NC%
echo   cd %SOURCE_DIR%/%BUILD_DIR%
echo   make check TESTS=error_handling_fuzz_test VERBOSE=1
echo.
echo %GREEN%To run the example again:%NC%
echo   %SOURCE_DIR%/%BUILD_DIR%/examples/error_handling_example
echo.
echo %YELLOW%Note:%NC% You can customize the build by modifying the options at the top of this script.
echo.
pause
