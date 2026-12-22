@echo off
title Uninstall Smart Priority Task Manager
echo Removing Smart Priority Task Manager shortcuts and installed binaries...
powershell -NoProfile -ExecutionPolicy Bypass -Command ^
  "$sm = Join-Path ([Environment]::GetFolderPath('Programs')) 'Smart Priority Task Manager.lnk'; " ^
  "$dk = Join-Path ([Environment]::GetFolderPath('Desktop')) 'Smart Priority Task Manager.lnk'; " ^
  "foreach ($p in @($sm, $dk)) { if (Test-Path $p) { Remove-Item -Force $p; Write-Host 'Removed:' $p } }"
set "INSTALL_DIR=%LOCALAPPDATA%\Programs\SmartPriorityTaskManager"
if exist "%INSTALL_DIR%" (
    rmdir /S /Q "%INSTALL_DIR%"
    echo Removed: %INSTALL_DIR%
)
echo Done! (Your saved tasks JSON in AppData was kept safe.)
pause
