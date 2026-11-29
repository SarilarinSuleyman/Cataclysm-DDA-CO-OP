@echo off
rem Checks the co-op network layer (Winsock) on this PC without the game.
cd /d "%~dp0"
coop_net_selftest.exe
echo.
if errorlevel 1 (echo RESULT: FAILED - please send this window's text.) else (echo RESULT: all checks passed.)
pause
