@echo off
REM ==========================================================================
REM  Made by "broskie38." on unknowncheats !!
REM ==========================================================================

setlocal enabledelayedexpansion

echo.
echo ========================================
echo  Shared-Memory Driver Build
echo ========================================
echo.

pushd "%~dp0"

set "VC=C:\Program Files\Microsoft Visual Studio\18\Community\VC"
set "WDK=C:\Program Files (x86)\Windows Kits\10"
set "WDK_VER=10.0.28000.0"
set "ARCH=x64"

set "VCVARS=!VC!\Auxiliary\Build\vcvars64.bat"
if not exist "!VCVARS!" (
    echo [-] vcvars64.bat not found at !VCVARS!
    goto :fail
)

set "NTDDK=!WDK!\Include\!WDK_VER!\km\ntddk.h"
if not exist "!NTDDK!" (
    echo [-] WDK !WDK_VER! headers not found at !WDK!\Include\!WDK_VER!\km
    goto :fail
)

echo [*] Loading VS x64 environment...
call "!VCVARS!" >nul 2>&1
if errorlevel 1 (
    echo [-] vcvars64.bat failed.
    goto :fail
)

set "INCLUDE=!WDK!\Include\!WDK_VER!\km;!WDK!\Include\!WDK_VER!\shared;!WDK!\Include\!WDK_VER!\um;!INCLUDE!"
set "LIB=!WDK!\Lib\!WDK_VER!\km\!ARCH!;!LIB!"
set "PATH=!WDK!\bin\!WDK_VER!\!ARCH!;!PATH!"

if not exist "bin\Release" mkdir "bin\Release"
if not exist "obj\Release" mkdir "obj\Release"

if exist "bin\Release\ksthunk.map" del /q "bin\Release\ksthunk.map"
if exist "bin\Release\ksthunk.hex" del /q "bin\Release\ksthunk.hex"

echo [*] Compiling driver...
cl.exe /c /nologo /W3 /O2 /Oi /Oy /GS- /GR- /Gm- /GF /EHsc /kernel ^
    /std:c++17 /DSHMKERNEL ^
    /D_AMD64_ /D_M_X64 /D_M_AMD64 /D_WIN64 /DNDEBUG ^
    /D_WIN32_WINNT=0x0A00 /DNTDDI_VERSION=0x0A000000 ^
    /D_CRT_SECURE_NO_WARNINGS ^
    /I. ^
    /Fo"obj\Release\\" main.cpp driverapi.cpp state.cpp processops.cpp transfer.cpp imagehide.cpp dispatcher.cpp channel.cpp

if errorlevel 1 (
    echo.
    echo [-] Compilation failed.
    goto :fail
)

echo [*] Linking driver...
link.exe /nologo /SUBSYSTEM:NATIVE /DRIVER /MACHINE:x64 ^
    /NODEFAULTLIB /ENTRY:DriverEntry ^
    /FIXED:NO /DYNAMICBASE /INCREMENTAL:NO /OPT:REF /OPT:ICF ^
    /MERGE:INIT=.text ^
    /OUT:"bin\Release\ksthunk.sys" ^
    "obj\Release\main.obj" ^
    "obj\Release\driverapi.obj" ^
    "obj\Release\state.obj" ^
    "obj\Release\processops.obj" ^
    "obj\Release\transfer.obj" ^
    "obj\Release\imagehide.obj" ^
    "obj\Release\dispatcher.obj" ^
    "obj\Release\channel.obj" ^
    ntoskrnl.lib hal.lib BufferOverflowK.lib libcntpr.lib

if errorlevel 1 (
    echo.
    echo [-] Linking failed.
    goto :fail
)

echo.
if not exist "bin\Release\ksthunk.sys" (
    echo [-] ksthunk.sys was not produced.
    goto :fail
)

echo [+] ========================================
echo [+] Build complete
echo [+] ========================================
echo [+] Output: %CD%\bin\Release\ksthunk.sys
certutil -hashfile "bin\Release\ksthunk.sys" SHA256 2>nul | findstr /v "hash"
echo.
popd

if /I not "%~1"=="nopause" pause
exit /b 0

:fail
echo.
popd
if /I not "%~1"=="nopause" pause
exit /b 1
