:: ChatGPT asf
@echo off
setlocal EnableDelayedExpansion

set "INSTALL_DIR=%~dp0hydro"
set "REMOTE_META=https://raw.githubusercontent.com/hydrophobis/standard/refs/heads/main/meta.txt"

set "TMP_META=%TEMP%\meta.txt"
set "TMP_ZIP=%TEMP%\hydro.zip"

set "META_SOURCE=%REMOTE_META%"

if exist "%INSTALL_DIR%\meta_dev.txt" (
    echo Using development metadata.
    set "META_SOURCE=%INSTALL_DIR%\meta_dev.txt"
) else (
    echo Using remote metadata.
)

echo %META_SOURCE% | findstr /B /I "http" >nul
if not errorlevel 1 (
    powershell -NoProfile -Command ^
        "Invoke-WebRequest '%META_SOURCE%' -OutFile '%TMP_META%'"
    set "META_FILE=%TMP_META%"
) else (
    set "META_FILE=%META_SOURCE%"
)

if not exist "%META_FILE%" (
    echo Failed to locate metadata.
    exit /b 1
)

for /f "tokens=1,* delims==" %%A in (%META_FILE%) do (
    if /I "%%A"=="Name" set "REMOTE_NAME=%%B"
    if /I "%%A"=="Version" set "REMOTE_VERSION=%%B"
    if /I "%%A"=="Archive" set "ARCHIVE=%%B"
)

if not defined REMOTE_VERSION (
    echo Invalid metadata.
    exit /b 1
)

echo.
echo Library: %REMOTE_NAME%
echo Remote version: %REMOTE_VERSION%

set "LOCAL_VERSION=0.0.0"

if exist "%INSTALL_DIR%\meta.txt" (
    for /f "tokens=1,* delims==" %%A in (%INSTALL_DIR%\meta.txt%) do (
        if /I "%%A"=="Version" set "LOCAL_VERSION=%%B"
    )
)

echo Installed version: %LOCAL_VERSION%

if "%REMOTE_VERSION%"=="%LOCAL_VERSION%" (
    echo Hydro is already up to date.
    goto cleanup
)

echo.
echo Updating Hydro...

echo %ARCHIVE% | findstr /B /I "http" >nul
if errorlevel 1 (
    echo Copying local development files...

    if exist "%INSTALL_DIR%" (
        rmdir /S /Q "%INSTALL_DIR%"
    )

    mkdir "%INSTALL_DIR%"
    xcopy "%ARCHIVE%" "%INSTALL_DIR%" /E /I /Y >nul

    goto done
)

echo Downloading archive...

powershell -NoProfile -Command ^
    "Invoke-WebRequest '%ARCHIVE%' -OutFile '%TMP_ZIP%'"

if not exist "%TMP_ZIP%" (
    echo Failed to download archive.
    exit /b 1
)

if exist "%INSTALL_DIR%" (
    echo Removing old installation...
    rmdir /S /Q "%INSTALL_DIR%"
)

mkdir "%INSTALL_DIR%"

echo Extracting...

powershell -NoProfile -Command ^
    "Expand-Archive '%TMP_ZIP%' -DestinationPath '%INSTALL_DIR%' -Force"

:done
echo.
echo Hydro updated to %REMOTE_VERSION%.

:cleanup
if exist "%TMP_ZIP%" del "%TMP_ZIP%"
if exist "%TMP_META%" del "%TMP_META%"

endlocal