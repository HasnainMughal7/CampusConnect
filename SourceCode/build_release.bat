@echo off
setlocal enabledelayedexpansion

title Campus Connect Release Builder

echo ==========================================
echo      Campus Connect - Release Builder
echo ==========================================
echo.

set ROOT=%~dp0
set FRONTEND_DIR=%ROOT%SourceCode\frontend
set RELEASE_DIR=%ROOT%ReleaseBuild

echo [1/5] Checking Qt deployment tool...
where windeployqt >nul 2>nul
if errorlevel 1 (
    echo [ERROR] windeployqt not found.
    echo Open this script from the Qt MinGW command prompt OR add Qt bin folder to PATH.
    echo Example path: C:\Qt\6.11.0\mingw_64\bin
    pause
    exit /b 1
)

echo [OK] windeployqt found.
echo.

echo [2/5] Build the frontend in Qt Creator using Release mode first.
echo Press any key after the Release build is done.
pause >nul

echo.
echo [3/5] Searching for Release CampusConnect.exe...

set FOUND_EXE=
for /r "%FRONTEND_DIR%" %%F in (CampusConnect.exe) do (
    echo %%F | findstr /i "Release" >nul
    if not errorlevel 1 (
        set FOUND_EXE=%%F
    )
)

if "%FOUND_EXE%"=="" (
    echo [ERROR] Release CampusConnect.exe not found.
    echo Build the Qt project in Release mode first.
    pause
    exit /b 1
)

echo Found exe:
echo %FOUND_EXE%
echo.

echo [4/5] Creating ReleaseBuild folder...
if exist "%RELEASE_DIR%" (
    rmdir /s /q "%RELEASE_DIR%"
)
mkdir "%RELEASE_DIR%"
copy "%FOUND_EXE%" "%RELEASE_DIR%\" >nul

echo.
echo [5/5] Deploying Qt DLLs...
windeployqt "%RELEASE_DIR%\CampusConnect.exe"

if errorlevel 1 (
    echo [ERROR] windeployqt failed.
    pause
    exit /b 1
)

echo.
echo Release build created successfully:
echo %RELEASE_DIR%
echo.
echo Now you can run start.bat without opening Qt Creator.
pause
