@echo off
rem CDDA co-op prototype: start the HOST and accept players from the LAN.
rem Usage: Start-Host-LAN.bat [port]   (default 7777)
setlocal
cd /d "%~dp0"
set "PORT=7777"
if not "%~1"=="" set "PORT=%~1"
set "UD=%~dp0userdata\host"
if not exist "%UD%\config" mkdir "%UD%\config"
if not exist "%UD%\config\options.json" (
  > "%UD%\config\options.json" echo [{"name":"COOP_CLOCK_SCHEDULER","value":"true"}]
)
set "CATA_COOP_HOST=%PORT%"
set "CATA_COOP_BIND=0.0.0.0"
set "CATA_COOP_INFO=%UD%\coop_host_info.txt"
echo Starting the co-op HOST for the LAN on port %PORT%.
echo If Windows Firewall asks, allow access on PRIVATE networks.
echo Other players connect with:  Start-Client.bat ^<one of these addresses^>:%PORT%
ipconfig | findstr /i "IPv4"
start "CDDA co-op host (LAN)" "%~dp0cataclysm-tiles.exe" --userdir "%UD%"
pause
