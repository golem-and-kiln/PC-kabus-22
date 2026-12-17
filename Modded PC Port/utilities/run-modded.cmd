@echo off
setlocal enabledelayedexpansion

set "SCRIPT_DIR=%~dp0"
for %%I in ("%SCRIPT_DIR%..") do set "GAME_DIR=%%~fI"

set "MODDED_DIR=%GAME_DIR%\Modded"
set "MODS_DIR=%GAME_DIR%\mods"
set "USER_DATA=%MODDED_DIR%\User Data"

:: 1. Ensure 100% self-contained User Data subdirectories exist
if not exist "%USER_DATA%\Configs" mkdir "%USER_DATA%\Configs"
if not exist "%USER_DATA%\Logs" mkdir "%USER_DATA%\Logs"
if not exist "%USER_DATA%\Save" mkdir "%USER_DATA%\Save"
if not exist "%USER_DATA%\Screenshots" mkdir "%USER_DATA%\Screenshots"

:: 2. Ensure _data\saves is bridged via junction into User Data\Save
if exist "%MODDED_DIR%\_data\saves" (
    fsutil reparsepoint query "%MODDED_DIR%\_data\saves" >nul 2>&1
    if errorlevel 1 (
        move /y "%MODDED_DIR%\_data\saves\*" "%USER_DATA%\Save\" >nul 2>&1
        rmdir "%MODDED_DIR%\_data\saves" >nul 2>&1
        mklink /J "%MODDED_DIR%\_data\saves" "%USER_DATA%\Save" >nul 2>&1
    )
) else (
    if not exist "%MODDED_DIR%\_data" mkdir "%MODDED_DIR%\_data" >nul 2>&1
    mklink /J "%MODDED_DIR%\_data\saves" "%USER_DATA%\Save" >nul 2>&1
)

:: 3. Ensure K22.ini, options.k22, ftz.k22, rmo.k22, and acklog.txt are bridged to User Data
if not exist "%USER_DATA%\Configs\K22.ini" (
    if exist "%MODS_DIR%\K22.ini" copy /y "%MODS_DIR%\K22.ini" "%USER_DATA%\Configs\K22.ini" >nul
)
if not exist "%MODDED_DIR%\K22.ini" (
    mklink /H "%MODDED_DIR%\K22.ini" "%USER_DATA%\Configs\K22.ini" >nul 2>&1
)

if not exist "%USER_DATA%\Configs\options.k22" (
    if exist "%MODS_DIR%\options.k22" copy /y "%MODS_DIR%\options.k22" "%USER_DATA%\Configs\options.k22" >nul
)
if not exist "%MODDED_DIR%\options.k22" (
    mklink /H "%MODDED_DIR%\options.k22" "%USER_DATA%\Configs\options.k22" >nul 2>&1
)

if exist "%USER_DATA%\Save\ftz.k22" (
    if not exist "%MODDED_DIR%\ftz.k22" mklink /H "%MODDED_DIR%\ftz.k22" "%USER_DATA%\Save\ftz.k22" >nul 2>&1
)
if exist "%USER_DATA%\Configs\rmo.k22" (
    if not exist "%MODDED_DIR%\rmo.k22" mklink /H "%MODDED_DIR%\rmo.k22" "%USER_DATA%\Configs\rmo.k22" >nul 2>&1
)

if not exist "%USER_DATA%\Logs\acklog.txt" type nul > "%USER_DATA%\Logs\acklog.txt"
if not exist "%MODDED_DIR%\acklog.txt" (
    mklink /H "%MODDED_DIR%\acklog.txt" "%USER_DATA%\Logs\acklog.txt" >nul 2>&1
)

:: 4. Enforce HighDPIAware & isolate any DXVK cache/logs to User Data\Logs
set "__COMPAT_LAYER=HighDPIAware"
set "DXVK_LOG_PATH=%USER_DATA%\Logs"
set "DXVK_STATE_CACHE_PATH=%USER_DATA%\Logs"

:: 5. Locate the 4GB Large-Address-Aware Widescreen executable
set "EXE_PATH=%MODDED_DIR%\K22_4GB.exe"
if not exist "%EXE_PATH%" (
    set "EXE_PATH=%MODDED_DIR%\K22.exe"
)

if not exist "%EXE_PATH%" (
    echo ======================================================================
    echo  Kabus 22 Launcher Error
    echo ======================================================================
    echo  Error: K22_4GB.exe / K22.exe not found in Modded\.
    echo  Please run build.cmd to populate Modded\ and apply Patch 1.8.5.
    echo ======================================================================
    pause
    exit /b 1
)

cd /d "%MODDED_DIR%"
start "" /wait "%EXE_PATH%" %*
set "EXIT_CODE=%ERRORLEVEL%"

:: 6. Post-run sweep: capture any newly written options, playtime, brightness, or screenshots into User Data
if exist "%MODDED_DIR%\options.k22" copy /y "%MODDED_DIR%\options.k22" "%USER_DATA%\Configs\options.k22" >nul 2>&1
if exist "%MODDED_DIR%\K22.ini" copy /y "%MODDED_DIR%\K22.ini" "%USER_DATA%\Configs\K22.ini" >nul 2>&1
if exist "%MODDED_DIR%\ftz.k22" copy /y "%MODDED_DIR%\ftz.k22" "%USER_DATA%\Save\ftz.k22" >nul 2>&1
if exist "%MODDED_DIR%\rmo.k22" copy /y "%MODDED_DIR%\rmo.k22" "%USER_DATA%\Configs\rmo.k22" >nul 2>&1
if exist "%MODDED_DIR%\shot_*" move /y "%MODDED_DIR%\shot_*" "%USER_DATA%\Screenshots\" >nul 2>&1

exit /b %EXIT_CODE%
