@echo off
REM ==========================================================================
REM  Made by "broskie38." on unknowncheats !!
REM ==========================================================================

setlocal EnableExtensions
cd /d "%~dp0"

set "PY_CMD=py -3"
%PY_CMD% -c "import sys" >nul 2>nul
if errorlevel 1 set "PY_CMD=python"

%PY_CMD% -c "import sys; sys.exit(0 if sys.version_info >= (3,10) else 1)" >nul 2>nul
if errorlevel 1 (
    echo.
    echo [x] Python 3.10 or newer is required.
    echo     Install it from https://www.python.org/downloads/ and run req.bat.
    echo.
    pause
    exit /b 1
)

%PY_CMD% main.py %*
if errorlevel 1 pause
exit /b 0
