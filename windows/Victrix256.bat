@echo off
rem Victrix256 Emulator launcher  (c) 2026 Mong00se
rem Double-click to start. Or drag a game (d64, prg, crt, tap, t64...) onto this file.
cd /d "%~dp0"
set EXE=%~dp0bin\x64sc.exe
if not exist "%EXE%" (echo bin\x64sc.exe not found & pause & exit /b 1)
if not exist "%~dp0roms\C64\kernal-901227-03.bin" (
  echo ROMs missing. Put your own Commodore ROM files in the roms folder - see roms\README-ROMS.txt
  pause & exit /b 1)
set "HERE=%~dp0"
if "%HERE:~-1%"=="\" set "HERE=%HERE:~0,-1%"
set "DIRS=%HERE%\roms;%HERE%"
if "%~1"=="" (
  start "" "%EXE%" -directory "%DIRS%"
) else (
  start "" "%EXE%" -directory "%DIRS%" -autostart "%~1"
)
