@echo off
rem First run: downloads Godot if missing and imports the art and sounds, then starts the game.
set "GODOT=%~dp0..\..\tools\godot\Godot_v4.7.2-stable_win64"
if not exist "%GODOT%.exe" powershell -ExecutionPolicy Bypass -File "%~dp0..\..\setup-godot.ps1"
echo Preparing the game...
"%GODOT%_console.exe" --headless --path "%~dp0." --import >nul 2>&1
start "" "%GODOT%.exe" --path "%~dp0."
