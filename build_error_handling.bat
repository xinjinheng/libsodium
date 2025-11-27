@echo off
setlocal enabledelayedexpansion

REM Build script for libsodium error handling framework (Windows)

REM Colors for output
set "RED=[91m"
set "GREEN=[92m"
set "YELLOW=[93m"
set "NC=[0m"

REM Configuration
set "BUILD_DIR=build"
set "SOURCE_DIR=."
set "INSTALL_DIR=install"

REM Options
set "ENABLE_ERROR_HANDLING=1"
set "ENABLE_NULL_POINTER_PROTECTION=1"
set "ENABLE_MEMORY_PROTECTION=1"
set "ENABLE_NETWORK_PROTECTION=1"
set "ENABLE_STACK_TRACE=0"

REM Print header
echo %GREEN%libsodium Error Handling Framework Build Script (Windows)%NC%
echo ============================================================
echo.

REM Check for cmake
cmake --version >nul 2>&1
if errorlevel 1 (
    echo %RED%Error: cmake is not installed or not in PATH%NC%
    pause
    exit /b 1
)

REM Check for MSBuild
where MSBuild >nul 2>&1
if errorlevel 1 (
    echo %RED%Error: MSBuild is not installed or not in PATH%NC%
    echo Please install Visual Studio with C++ build tools
    pause
    exit /b 1
)

REM Clean previous build
echo %YELLOW%Cleaning previous build...%NC%
if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
if exist "%INSTALL_DIR%" rmdir /s /q "%INSTALL_DIR%"

REM Create build directory
echo %YELLOW%Creating build directory...%NC%
mkdir "%BUILD_DIR%" 2>nul
cd "%BUILD_DIR%"

REM Run cmake
echo %YELLOW%Configuring with cmake...%NC%
cmake "%SOURCE_DIR%\src\libsodium" ^
    -G "Visual Studio 16 2019" ^
    -A x64 ^
    -DCMAKE_BUILD_TYPE=Debug ^
    -DSODIUM_ENABLE_ERROR_HANDLING=%ENABLE_ERROR_HANDLING% ^
    -DSODIUM_ENABLE_NULL_POINTER_PROTECTION=%ENABLE_NULL_POINTER_PROTECTION% ^
    -DSODIUM_ENABLE_MEMORY_PROTECTION=%ENABLE_MEMORY_PROTECTION% ^
    -DSODIUM_ENABLE_NETWORK_PROTECTION=%ENABLE_NETWORK_PROTECTION% ^
    -DSODIUM_ENABLE_STACK_TRACE=%ENABLE_STACK_TRACE% ^
    -DCMAKE_INSTALL_PREFIX="%SOURCE_DIR%\%INSTALL_DIR%"

if errorlevel 1 (
    echo %RED%Error: cmake configuration failed%NC%
    pause
    exit /b 1
)

REM Build
echo %YELLOW%Building libsodium...%NC%
MSBuild libsodium.sln /p:Configuration=Debug /m

if errorlevel 1 (
    echo %RED%Error: build failed%NC%
    pause
    exit /b 1
)

REM Install
echo %YELLOW%Installing libsodium...%NC%
MSBuild INSTALL.vcxproj /p:Configuration=Debug

if errorlevel 1 (
    echo %RED%Error: install failed%NC%
    pause
    exit /b 1
)

REM Build examples
echo %YELLOW%Building examples...%NC%
cd "%SOURCE_DIR%"
mkdir "%BUILD_DIR%\examples" 2>nul
cd "%BUILD_DIR%\examples"

cmake "%SOURCE_DIR%\examples" ^
    -G "Visual Studio 16 2019" ^
    -A x64 ^
    -DCMAKE_BUILD_TYPE=Debug ^
    -DCMAKE_PREFIX_PATH="%SOURCE_DIR%\%INSTALL_DIR%"

if errorlevel 1 (
    echo %RED%Error: cmake configuration for examples failed%NC%
    pause
    exit /b 1
)

MSBuild error_handling_example.sln /p:Configuration=Debug /m

if errorlevel 1 (
    echo %RED%Error: example build failed%NC%
    pause
    exit /b 1
)

REM Run tests
echo %YELLOW%Running tests...%NC%
cd "%SOURCE_DIR%\%BUILD_DIR%"

REM Run unit tests
echo %GREEN%
Running unit tests...%NC%
ctest -R error_handling_test -v

REM Run fuzz tests (optional, can be time-consuming)
set /p RUN_FUZZ="%YELLOW%Run fuzz tests? (y/N): %NC%"
if /i "!RUN_FUZZ!"=="y" (
    echo %GREEN%Running fuzz tests...%NC%
    ctest -R error_handling_fuzz_test -v
)

REM Run example
echo %YELLOW%
Running example...%NC%
.\examples\Debug\error_handling_example.exe

REM Print summary
echo.
echo %GREEN%===========================================================%NC%
echo %GREEN%Build completed successfully!%NC%
echo %GREEN%===========================================================%NC%
echo %YELLOW%Build directory:%NC% %SOURCE_DIR%\%BUILD_DIR%
echo %YELLOW%Install directory:%NC% %SOURCE_DIR%\%INSTALL_DIR%
echo %YELLOW%Examples directory:%NC% %SOURCE_DIR%\%BUILD_DIR%\examples
echo %YELLOW%Tests directory:%NC% %SOURCE_DIR%\%BUILD_DIR%\test\default
echo.
echo %GREEN%To run tests again:%NC%
echo   cd %SOURCE_DIR%\%BUILD_DIR%
echo   ctest -R error_handling_test -v
echo.
echo %GREEN%To run fuzz tests again:%NC%
echo   cd %SOURCE_DIR%\%BUILD_DIR%
echo   ctest -R error_handling_fuzz_test -v
echo.
echo %GREEN%To run the example again:%NC%
echo   %SOURCE_DIR%\%BUILD_DIR%\examples\Debug\error_handling_example.exe
echo.
echo %YELLOW%Note:%NC% You can customize the build by modifying the options at the top of this script.

echo.
pause
