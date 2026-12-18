@echo off
rem Victrix256 Emulator launcher  (c) 2026 Mong00se
rem Double-click to start. Or drag a game (d64, prg, crt, tap, t64...) onto this file.
rem (bin\x64sc.exe can be started directly too.)
cd /d "%~dp0"
if not exist "%~dp0bin\x64sc.exe" (echo bin\x64sc.exe not found & pause & exit /b 1)
if not exist "%~dp0C64\kernal-901227-03.bin" (
  echo ROMs missing. Put your own Commodore ROM files in the C64 and DRIVES folders - see PUT-ROMS-HERE.txt in them.
  pause & exit /b 1)
if "%~1"=="" (
  start "" "%~dp0bin\x64sc.exe"
) else (
  start "" "%~dp0bin\x64sc.exe" -autostart "%~1"
)
