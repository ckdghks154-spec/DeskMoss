@echo off
rem Developer build only (never shipped): dew always full, progress saved to %APPDATA%\DeskMoss\save.dev.json
rem (your real save.json is untouched). Builds build-dev\DeskMoss-dev.exe if needed, then starts it.
setlocal
set DM_NO_SYNC=1
call "%~dp0..\build.bat" dev || exit /b 1
start "" "%~dp0..\build-dev\DeskMoss-dev.exe"
