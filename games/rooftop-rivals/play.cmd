@echo off
rem Run Rooftop Rivals in MAME. Set MAMEDIR if MAME is installed elsewhere.
if not defined MAMEDIR if exist "%~dp0..\..\mame\mame0289b_x64\mame.exe" set "MAMEDIR=%~dp0..\..\mame\mame0289b_x64"
if not defined MAMEDIR set "MAMEDIR=%USERPROFILE%\Documents\Mostro\mame0289b_x64"
rem Use a local build if there is one, otherwise the ready-made ROM.
set "ROM=%~dp0out\rom.bin"
if not exist "%ROM%" set "ROM=%~dp0release\rooftoprivals.bin"
if not exist "%ROM%" (echo ROM not found: run build.sh first & pause & exit /b 1)
if not exist "%MAMEDIR%\mame.exe" (echo mame.exe not found in %MAMEDIR% & pause & exit /b 1)
cd /d "%MAMEDIR%"
"%MAMEDIR%\mame.exe" genesis -cart "%ROM%" -skip_gameinfo -window
