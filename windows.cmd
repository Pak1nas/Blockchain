@echo off
cd /d "%~dp0"
where npm.cmd >nul 2>nul || goto missing
if not exist "node_modules\solc\index.js" call npm.cmd ci
if errorlevel 1 goto failed
call npm.cmd test
if errorlevel 1 goto failed
call npm.cmd start
if errorlevel 1 goto failed
exit /b 0
:missing
echo Install Node.js 24 and open a new terminal.
:failed
pause
exit /b 1
