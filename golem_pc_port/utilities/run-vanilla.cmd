@echo off
setlocal enabledelayedexpansion

set "SCRIPT_DIR=%~dp0"
for %%I in ("%SCRIPT_DIR%..") do set "GAME_DIR=%%~fI"

set "VANILLA_DIR=%GAME_DIR%\Vanilla"
set "EXE_PATH=%VANILLA_DIR%\Kabus22.exe"
if not exist "%EXE_PATH%" (
    set "EXE_PATH=%VANILLA_DIR%\K22.exe"
)

if not exist "%EXE_PATH%" (
    echo ======================================================================
    echo  Kabus 22 ^(Vanilla^) Launcher
    echo ======================================================================
    echo  Error: Retail binaries not found in "%VANILLA_DIR%\".
    echo ======================================================================
    pause
    exit /b 1
)

echo ======================================================================
echo  Launching Kabus 22 ^(Vanilla Reference^)
echo ======================================================================
cd /d "%VANILLA_DIR%"
start "" /wait "%EXE_PATH%" %*
exit /b %ERRORLEVEL%
