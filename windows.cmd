@echo off
cd /d "%~dp0"
set "PY=py -3"
where py >nul 2>nul || set "PY=python"
if not exist ".venv\Scripts\python.exe" %PY% -m venv .venv
if not exist ".venv\Scripts\python.exe" goto failed
set "P=.venv\Scripts\python.exe"
"%P%" build.py || goto failed
"%P%" test_offline.py || goto failed
"%P%" setup_core.py || goto failed
"%P%" lab.py --hold || goto failed
echo Done. Open results\ATASKAITA.md
pause
exit /b 0
:failed
echo Check the error above. See README.md.
pause
exit /b 1
