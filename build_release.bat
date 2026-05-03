@echo off
set PATH=C:\Qt\6.11.0\mingw_64\bin;%PATH%
setlocal enabledelayedexpansion

title Campus Connect Release Builder

echo ==========================================
echo      Campus Connect - Release Builder
echo ==========================================
echo.

set ROOT=%~dp0
set BUILD_DIR=%ROOT%SourceCode\frontend\build
set RELEASE_DIR=%ROOT%ReleaseBuild
set FOUND_EXE=

echo [1/5] Checking Qt deployment tool...
where windeployqt >nul 2>nul
if errorlevel 1 (
    echo [ERROR] windeployqt not found.
    echo Run this first:
    echo set PATH=C:\Qt\6.11.0\mingw_64\bin;%%PATH%%
    pause
    exit /b 1
)

echo [OK] windeployqt found.
echo.

echo [2/5] Make sure frontend is built in Qt Creator using Release mode.
pause

echo.
echo [3/5] Searching for real Release CampusConnect.exe...
echo.

REM Preferred direct locations first
if exist "%BUILD_DIR%\Desktop_Qt_6_11_0_MinGW_64_bit-Release\CampusConnect.exe" (
    set "FOUND_EXE=%BUILD_DIR%\Desktop_Qt_6_11_0_MinGW_64_bit-Release\CampusConnect.exe"
)

if "!FOUND_EXE!"=="" (
    if exist "%BUILD_DIR%\CampusConnect.exe" (
        set "FOUND_EXE=%BUILD_DIR%\CampusConnect.exe"
    )
)

REM Fallback search: only accept real files, ignore temporary/internal folders
if "!FOUND_EXE!"=="" (
    for /r "%BUILD_DIR%" %%F in (CampusConnect.exe) do (
        if exist "%%F" (
            set "CANDIDATE=%%F"

            echo !CANDIDATE! | findstr /i "\\Testing\\" >nul
            if errorlevel 1 (
                echo !CANDIDATE! | findstr /i "\\Temporary\\" >nul
                if errorlevel 1 (
                    echo !CANDIDATE! | findstr /i "\\.cmake\\" >nul
                    if errorlevel 1 (
                        echo !CANDIDATE! | findstr /i "\\.qt\\" >nul
                        if errorlevel 1 (
                            echo !CANDIDATE! | findstr /i "\\.qtcreator\\" >nul
                            if errorlevel 1 (
                                echo !CANDIDATE! | findstr /i "\\.qtc_clangd\\" >nul
                                if errorlevel 1 (
                                    echo !CANDIDATE! | findstr /i "\\CMakeFiles\\" >nul
                                    if errorlevel 1 (
                                        echo Found valid exe: !CANDIDATE!
                                        set "FOUND_EXE=!CANDIDATE!"
                                    )
                                )
                            )
                        )
                    )
                )
            )
        )
    )
)

echo.

if "!FOUND_EXE!"=="" (
    echo [ERROR] No valid Release exe found.
    echo.
    echo Please do this:
    echo 1. Open Qt Creator
    echo 2. Select Release mode
    echo 3. Build ^> Clean Project
    echo 4. Build ^> Rebuild Project
    echo 5. Run this build_release.bat again
    echo.
    pause
    exit /b 1
)

if not exist "!FOUND_EXE!" (
    echo [ERROR] Selected exe does not exist:
    echo !FOUND_EXE!
    pause
    exit /b 1
)

echo Selected exe:
echo !FOUND_EXE!
echo.

echo [4/5] Creating ReleaseBuild folder...

if exist "%RELEASE_DIR%" (
    rmdir /s /q "%RELEASE_DIR%"
)

mkdir "%RELEASE_DIR%"

copy /Y "!FOUND_EXE!" "%RELEASE_DIR%\CampusConnect.exe" >nul

if not exist "%RELEASE_DIR%\CampusConnect.exe" (
    echo [ERROR] Failed to copy CampusConnect.exe.
    echo Source:
    echo !FOUND_EXE!
    echo Destination:
    echo %RELEASE_DIR%\CampusConnect.exe
    pause
    exit /b 1
)

echo [OK] Exe copied successfully.
echo.

echo [5/5] Deploying Qt DLLs...
windeployqt "%RELEASE_DIR%\CampusConnect.exe"

if errorlevel 1 (
    echo [ERROR] windeployqt failed.
    pause
    exit /b 1
)

echo.
echo ==========================================
echo Release build created successfully!
echo Folder:
echo %RELEASE_DIR%
echo ==========================================
echo.

pause