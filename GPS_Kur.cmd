@echo off
setlocal
cd /d "%~dp0"
echo Savana GPS - local road data setup
echo Stop the server first.
set "GTA="
set /p "GTA=GTA San Andreas folder or extracted nodes folder (without quotes): "
if not defined GTA goto done
if not exist "server\scriptfiles\cef\savana055\" (
 echo Install v0.55 in the current server folder first.
 goto done
)
where py >nul 2>nul
if not errorlevel 1 (
 py -3 import_gps_roads.py "%GTA%" "server\scriptfiles\cef\savana055\gps-roads.json"
) else (
 python import_gps_roads.py "%GTA%" "server\scriptfiles\cef\savana055\gps-roads.json"
)
if errorlevel 1 echo Setup failed. Check Python 3 and the original game path.
:done
pause
