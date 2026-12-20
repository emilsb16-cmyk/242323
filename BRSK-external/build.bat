@echo off
REM ==========================================================================
REM  Made by "broskie38." on unknowncheats !!
REM ==========================================================================

setlocal

:: Paths
set "PROJ_DIR=%~dp0"
set "VS_ROOT=C:\Program Files\Microsoft Visual Studio\18\Community"
set "VCVARS=%VS_ROOT%\VC\Auxiliary\Build\vcvarsall.bat"
set "MSBUILD=%VS_ROOT%\MSBuild\Current\Bin\amd64\MSBuild.exe"

:: Verify VS exists
if not exist "%VCVARS%" (
    echo ERROR: vcvarsall.bat not found at %VCVARS%
    pause
    exit /b 1
)
if not exist "%MSBUILD%" (
    echo ERROR: MSBuild.exe not found at %MSBUILD%
    pause
    exit /b 1
)

:: Set up x64 MSVC environment
call "%VCVARS%" x64

:: Build
echo Building BRSK-external (x64 Release)...
"%MSBUILD%" "%PROJ_DIR%BRSK-external.vcxproj" /p:Configuration=Release /p:Platform=x64 /m

if %errorlevel% neq 0 (
    echo.
    echo BUILD FAILED with error code %errorlevel%
    pause
    exit /b %errorlevel%
)

echo.
echo BUILD SUCCEEDED
echo Output: %PROJ_DIR%build\Release\BRSK-external.exe
pause
