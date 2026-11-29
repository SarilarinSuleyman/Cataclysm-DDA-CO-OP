@echo off
rem CDDA co-op prototype: start a CLIENT that joins a host.
rem Usage: Start-Client.bat [address:port]   (default 127.0.0.1:7777)
rem A second client on the same PC: Start-Client.bat 127.0.0.1:7777 2
setlocal
cd /d "%~dp0"
set "TARGET=127.0.0.1:7777"
if not "%~1"=="" set "TARGET=%~1"
set "NAME=client"
if not "%~2"=="" set "NAME=client%~2"
set "UD=%~dp0userdata\%NAME%"
if not exist "%UD%" mkdir "%UD%"
set "CATA_COOP_CONNECT=%TARGET%"
echo Starting a co-op CLIENT for %TARGET% (user folder: userdata\%NAME%).
echo In the game: New Game, then Play Now! (Default Scenario). It is a scratch game; nothing is saved.
start "CDDA co-op client" "%~dp0cataclysm-tiles.exe" --userdir "%UD%"
