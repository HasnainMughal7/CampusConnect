@echo off
setlocal enabledelayedexpansion

title Campus Connect Launcher

echo ==========================================
echo        Campus Connect - OOP Project
echo ==========================================
echo.

echo Starting Campus Connect desktop app...
echo.

set ROOT=%~dp0
set FRONTEND_EXE=%ROOT%ReleaseBuild\CampusConnect.exe

if not exist "%FRONTEND_EXE%" (
    set FRONTEND_EXE=%ROOT%..\ReleaseBuild\CampusConnect.exe
)

if exist "%FRONTEND_EXE%" (
    start "" "%FRONTEND_EXE%"
    echo Campus Connect started successfully.
    echo.
    echo Note: Backend is hosted online, so this launcher does not start Node.js.
    pause
    exit /b 0
)

echo [ERROR] Frontend release exe not found.
echo Expected one of these paths:
echo %ROOT%ReleaseBuild\CampusConnect.exe
echo %ROOT%..\ReleaseBuild\CampusConnect.exe
echo.
echo Please build the frontend in Release mode and run build_release.bat first.
pause
exit /b 1
