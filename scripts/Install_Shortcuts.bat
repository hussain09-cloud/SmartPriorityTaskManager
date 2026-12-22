@echo off
setlocal
title Install Smart Priority Task Manager

echo ================================================================
echo   Smart Priority Task Manager - Quick Windows Setup
echo   (No Qt Creator or coding tools required!)
echo ================================================================
echo.

set "SRC_DIR=%~dp0"
if "%SRC_DIR:~-1%"=="\" set "SRC_DIR=%SRC_DIR:~0,-1%"
set "INSTALL_DIR=%LOCALAPPDATA%\Programs\SmartPriorityTaskManager"

echo [1/2] Copying standalone app to %INSTALL_DIR%...
if not exist "%INSTALL_DIR%" mkdir "%INSTALL_DIR%"
xcopy /E /I /Y /Q "%SRC_DIR%\*" "%INSTALL_DIR%\" >nul
if exist "%INSTALL_DIR%\Install_Shortcuts.bat" del /F /Q "%INSTALL_DIR%\Install_Shortcuts.bat" >nul

echo [2/2] Creating Start Menu (Windows Search) & Desktop shortcuts...
powershell -NoProfile -ExecutionPolicy Bypass -Command ^
  "$ws = New-Object -ComObject WScript.Shell; " ^
  "$exe = '%INSTALL_DIR%\SmartPriorityTaskManager.exe'; " ^
  "$ico = '%INSTALL_DIR%\app_icon.ico'; " ^
  "$sm = Join-Path ([Environment]::GetFolderPath('Programs')) 'Smart Priority Task Manager.lnk'; " ^
  "$dk = Join-Path ([Environment]::GetFolderPath('Desktop')) 'Smart Priority Task Manager.lnk'; " ^
  "foreach ($p in @($sm, $dk)) { " ^
  "  $s = $ws.CreateShortcut($p); " ^
  "  $s.TargetPath = $exe; " ^
  "  $s.WorkingDirectory = '%INSTALL_DIR%'; " ^
  "  $s.Description = 'Smart Priority Task Manager - Desktop Task Manager'; " ^
  "  if (Test-Path $ico) { $s.IconLocation = $ico + ',0' } else { $s.IconLocation = $exe + ',0' }; " ^
  "  $s.Save(); " ^
  "}; " ^
  "Write-Host '      Start Menu shortcut created.' ; " ^
  "Write-Host '      Desktop shortcut created.'"

echo.
echo ================================================================
echo   DONE! Smart Priority Task Manager is installed!
echo.
echo   - Press the Windows key and type: Smart Priority Task Manager
echo   - Or double-click the icon on your Desktop!
echo ================================================================
echo.
set /p LAUNCH="Launch Smart Priority Task Manager now? (Y/N): "
if /I "%LAUNCH%"=="Y" start "" "%INSTALL_DIR%\SmartPriorityTaskManager.exe"
exit /b 0
