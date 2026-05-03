@echo off
setlocal enabledelayedexpansion

title Campus Connect Launcher

echo ==========================================
echo        Campus Connect - OOP Project
echo ==========================================
echo.

set ROOT=%~dp0
set BACKEND_DIR=%ROOT%SourceCode\backend
set FRONTEND_EXE=%ROOT%ReleaseBuild\CampusConnect.exe

if not exist "%BACKEND_DIR%" (
    echo [ERROR] Backend folder not found: %BACKEND_DIR%
    pause
    exit /b 1
)

echo [1/4] Checking Node.js...
where node >nul 2>nul
if errorlevel 1 (
    echo [ERROR] Node.js is not installed.
    echo Please install Node.js first, then run this file again.
    echo Download: https://nodejs.org/
    pause
    exit /b 1
)

echo [OK] Node.js found.
echo.

echo [2/4] Checking backend .env...
if not exist "%BACKEND_DIR%\.env" (
    echo [WARNING] backend .env not found.
    if exist "%BACKEND_DIR%\.env.example" (
        copy "%BACKEND_DIR%\.env.example" "%BACKEND_DIR%\.env" >nul
        echo Created backend .env from .env.example.
        echo.
        echo IMPORTANT: Open SourceCode\backend\.env and paste your Supabase URL and service role key.
        echo Then run start.bat again.
        pause
        exit /b 1
    ) else (
        echo [ERROR] .env.example not found.
        pause
        exit /b 1
    )
)

echo [OK] .env found.
echo.

echo [3/4] Installing backend dependencies if needed...
cd /d "%BACKEND_DIR%"

if not exist "node_modules" (
    echo node_modules not found. Running npm install...
    call npm install
    if errorlevel 1 (
        echo [ERROR] npm install failed.
        pause
        exit /b 1
    )
) else (
    echo [OK] node_modules already exists.
)

echo.
echo Starting backend server in a new window...
start "Campus Connect Backend" cmd /k "cd /d %BACKEND_DIR% && npm start"

echo Waiting for backend to start...
timeout /t 4 /nobreak >nul

echo.
echo [4/4] Starting frontend app...

if exist "%FRONTEND_EXE%" (
    start "" "%FRONTEND_EXE%"
    echo.
    echo Campus Connect started successfully.
    echo Backend is running in a separate terminal window.
    echo.
    pause
    exit /b 0
)

echo [ERROR] Frontend release exe not found:
echo %FRONTEND_EXE%
echo.
echo Please build the frontend in Release mode and run build_release.bat first.
echo This final ZIP contains source code and release scripts, but the Qt executable must be built on your Windows PC.
pause
exit /b 1
