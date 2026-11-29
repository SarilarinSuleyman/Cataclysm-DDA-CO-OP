@echo off
rem CDDA co-op prototype: start the HOST (this PC only, 127.0.0.1).
rem Usage: Start-Host.bat [port]   (default 7777)
setlocal
cd /d "%~dp0"
set "PORT=7777"
if not "%~1"=="" set "PORT=%~1"
set "UD=%~dp0userdata\host"
if not exist "%UD%\config" mkdir "%UD%\config"
rem The host needs the clock-driven scheduler option; preset it once.
if not exist "%UD%\config\options.json" (
  > "%UD%\config\options.json" echo [{"name":"COOP_CLOCK_SCHEDULER","value":"true"}]
)
set "CATA_COOP_HOST=%PORT%"
set "CATA_COOP_INFO=%UD%\coop_host_info.txt"
echo Starting the co-op HOST on port %PORT% (user folder: userdata\host).
echo In the game: New Game, then Play Now! (Default Scenario).
start "CDDA co-op host" "%~dp0cataclysm-tiles.exe" --userdir "%UD%"
