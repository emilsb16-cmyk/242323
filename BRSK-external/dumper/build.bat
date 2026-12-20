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

%PY_CMD% -m PyInstaller --version >nul 2>nul
if errorlevel 1 (
    echo [*] PyInstaller is not installed. Installing it now...
    %PY_CMD% -m pip install --disable-pip-version-check pyinstaller
    if errorlevel 1 (
        echo.
        echo [x] Could not install PyInstaller.
        pause
        exit /b 1
    )
)

if not exist "build" mkdir "build"
if not exist "dist" mkdir "dist"

echo [*] Building RobRunOffsetsDumper.exe ...
%PY_CMD% -m PyInstaller ^
    --noconfirm ^
    --clean ^
    --onefile ^
    --console ^
    --name RobRunOffsetsDumper ^
    --distpath "dist" ^
    --workpath "build" ^
    --specpath "build" ^
    "main.py"

if errorlevel 1 (
    echo.
    echo [x] Build failed. Read the PyInstaller output above.
    pause
    exit /b 1
)

if exist "config.json" copy /Y "config.json" "dist\config.json" >nul

echo.
echo [ok] Built dist\RobRunOffsetsDumper.exe
echo     The exe uses config.json next to it when present.
pause
exit /b 0
