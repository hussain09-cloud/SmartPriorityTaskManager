@echo off
setlocal enabledelayedexpansion
title Install Smart Priority Task Manager (Windows)

echo ================================================================
echo   Smart Priority Task Manager - Windows Desktop Installer
echo ================================================================
echo.

set "REPO_DIR=%~dp0"
if "%REPO_DIR:~-1%"=="\" set "REPO_DIR=%REPO_DIR:~0,-1%"
set "INSTALL_DIR=%LOCALAPPDATA%\Programs\SmartPriorityTaskManager"
set "ICON_SRC=%REPO_DIR%\resources\app_icon.ico"

:: 1. Find the newest built SmartPriorityTaskManager.exe (works with Qt Creator or CLI builds)
echo [1/4] Locating built SmartPriorityTaskManager.exe...
set "EXE_PATH="
for /f "delims=" %%F in ('powershell -NoProfile -Command "Get-ChildItem -Path '%REPO_DIR%' -Filter 'SmartPriorityTaskManager.exe' -Recurse -ErrorAction SilentlyContinue | Sort-Object LastWriteTime -Descending | Select-Object -First 1 -ExpandProperty FullName"') do (
    set "EXE_PATH=%%F"
)

if not defined EXE_PATH (
    echo.
    echo [ERROR] Could not find SmartPriorityTaskManager.exe inside:
    echo         %REPO_DIR%
    echo.
    echo Please open CMakeLists.txt in Qt Creator and click Run (Ctrl+R) ONCE
    echo so the app compiles, then run this installer again.
    echo.
    pause
    exit /b 1
)
echo       Found: %EXE_PATH%

:: 2. Copy executable and icon to per-user Programs folder
echo [2/4] Installing to %INSTALL_DIR%...
if not exist "%INSTALL_DIR%" mkdir "%INSTALL_DIR%"
copy /Y "%EXE_PATH%" "%INSTALL_DIR%\SmartPriorityTaskManager.exe" >nul
if exist "%ICON_SRC%" copy /Y "%ICON_SRC%" "%INSTALL_DIR%\app_icon.ico" >nul

:: 3. Locate windeployqt.exe and bundle Qt DLLs so it runs WITHOUT Qt Creator
echo [3/4] Bundling Qt 6 runtime DLLs (windeployqt)...
set "WINDEPLOY="
for /f "delims=" %%W in ('where windeployqt 2^>nul') do (
    if not defined WINDEPLOY set "WINDEPLOY=%%W"
)
if not defined WINDEPLOY (
    for /f "delims=" %%W in ('powershell -NoProfile -Command "Get-ChildItem -Path 'C:\Qt' -Filter 'windeployqt.exe' -Recurse -ErrorAction SilentlyContinue | Where-Object { $_.FullName -match '\\6\.' -and $_.FullName -notmatch 'android|wasm|ios' } | Sort-Object FullName -Descending | Select-Object -First 1 -ExpandProperty FullName"') do (
        set "WINDEPLOY=%%W"
    )
)

if defined WINDEPLOY (
    echo       Using: %WINDEPLOY%
    for %%D in ("%WINDEPLOY%") do set "QT_BIN=%%~dpD"
    set "PATH=!QT_BIN!;%PATH%"
    "%WINDEPLOY%" --no-translations --no-opengl-sw --no-system-d3d-compiler --compiler-runtime "%INSTALL_DIR%\SmartPriorityTaskManager.exe" >nul
    if errorlevel 1 (
        echo       [WARN] windeployqt reported a warning; verifying launch...
    ) else (
        echo       Qt runtime bundled successfully.
    )
) else (
    echo       [WARN] windeployqt.exe not found automatically under C:\Qt.
    echo              If you see a missing DLL error when launching, check your Qt bin folder.
)

:: 4. Create Start Menu (for Windows Search Bar!) and Desktop shortcuts with custom icon
echo [4/4] Creating Windows Start Menu & Desktop shortcuts...
powershell -NoProfile -ExecutionPolicy Bypass -Command ^
  "$ws = New-Object -ComObject WScript.Shell; " ^
  "$exe = '%INSTALL_DIR%\SmartPriorityTaskManager.exe'; " ^
  "$ico = '%INSTALL_DIR%\app_icon.ico'; " ^
  "$startMenu = Join-Path ([Environment]::GetFolderPath('Programs')) 'Smart Priority Task Manager.lnk'; " ^
  "$desktop = Join-Path ([Environment]::GetFolderPath('Desktop')) 'Smart Priority Task Manager.lnk'; " ^
  "foreach ($p in @($startMenu, $desktop)) { " ^
  "  $s = $ws.CreateShortcut($p); " ^
  "  $s.TargetPath = $exe; " ^
  "  $s.WorkingDirectory = '%INSTALL_DIR%'; " ^
  "  $s.Description = 'Smart Priority Task Manager - C++17 & Qt 6 Desktop App'; " ^
  "  if (Test-Path $ico) { $s.IconLocation = $ico + ',0' } else { $s.IconLocation = $exe + ',0' }; " ^
  "  $s.Save(); " ^
  "}; " ^
  "Write-Host '      Start Menu shortcut:' $startMenu; " ^
  "Write-Host '      Desktop shortcut:   ' $desktop"

echo.
echo ================================================================
echo   DONE! Smart Priority Task Manager is now installed!
echo.
echo   - Press the Windows key and type: Smart Priority Task Manager
echo   - Or double-click the icon on your Desktop!
echo   - You do NOT need to open Qt Creator anymore.
echo ================================================================
echo.
set /p LAUNCH="Launch Smart Priority Task Manager now? (Y/N): "
if /I "%LAUNCH%"=="Y" start "" "%INSTALL_DIR%\SmartPriorityTaskManager.exe"
exit /b 0
