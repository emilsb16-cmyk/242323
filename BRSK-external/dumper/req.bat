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
    echo     Install it from https://www.python.org/downloads/
    echo.
    pause
    exit /b 1
)

echo [*] Python:
%PY_CMD% -c "import sys; print('    ' + sys.version.split()[0] + '  ' + sys.executable)"
echo.
echo [*] Installing requirements...
%PY_CMD% -m pip install --disable-pip-version-check --quiet -r requirements.txt
if errorlevel 1 (
    echo [!] pip install failed. This tool uses the standard library only, so it can still run.
) else (
    echo [ok] Requirements satisfied.
)
echo.
echo [*] Running the self-test...
%PY_CMD% main.py --selftest
if errorlevel 1 (
    echo.
    echo [!] Self-test failed. Read the FAIL lines above.
) else (
    echo.
    echo [ok] Self-test passed.
)
echo.
pause
