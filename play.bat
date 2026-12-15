@echo off
rem Sonic Jam - Vulkan renderer. Everything the game prints is saved to play_log.txt next to this file.
cd /d "%~dp0"
set SATURN_RENDERER=vulkan
set SATURN_NOWIDE=
if not exist "runner\saturnwin.exe" (
  echo runner\saturnwin.exe not found - build first.
  pause
  exit /b 1
)
"runner\saturnwin.exe" "games\sonicjam\game.toml" %* > play_log.txt 2>&1
set RC=%errorlevel%
if not "%RC%"=="0" (
  echo.
  echo Exited with code %RC%. Last lines of play_log.txt:
  echo ----------------------------------------
  powershell -NoProfile -Command "Get-Content play_log.txt -Tail 25"
  echo ----------------------------------------
  echo Attach play_log.txt when reporting a problem. Run play_software.bat for the CPU renderer meanwhile.
  pause
)
