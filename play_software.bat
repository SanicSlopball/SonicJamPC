@echo off
rem Sonic Jam - CPU renderer fallback.
cd /d "%~dp0"
set SATURN_RENDERER=software
"runner\saturnwin.exe" "games\sonicjam\game.toml" %*
if errorlevel 1 pause
