@echo off
rem Run Sunday Sevens in MAME. Uses only the MAME in mame\ of this repository.
set "MAMEDIR=%~dp0..\..\mame\mame0289b_x64"
rem Use a local build if there is one, otherwise the ready-made ROM.
set "ROM=%~dp0out\rom.bin"
if not exist "%ROM%" set "ROM=%~dp0release\sundaysevens-v.bin"
if not exist "%ROM%" (echo ROM not found: run build.sh first & pause & exit /b 1)
if not exist "%MAMEDIR%\mame.exe" (echo mame.exe not found in %MAMEDIR%: run setup-mame.ps1 & pause & exit /b 1)
cd /d "%MAMEDIR%"
"%MAMEDIR%\mame.exe" genesis -cart "%ROM%" -skip_gameinfo -window -rol
