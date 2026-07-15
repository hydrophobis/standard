@echo off
setlocal enabledelayedexpansion

set SQLITE_URL=https://www.sqlite.org/2026/sqlite-amalgamation-3530300.zip
set ZIP_FILE=sqlite3.zip
set DEST_DIR=external\sqlite3

echo Creating directory %DEST_DIR%...
if not exist "%DEST_DIR%" (
    mkdir "%DEST_DIR%"
)

echo Downloading SQLite3 from %SQLITE_URL%...
powershell -Command "[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12; Invoke-WebRequest -Uri '%SQLITE_URL%' -OutFile '%ZIP_FILE%'"

if not exist "%ZIP_FILE%" (
    echo Error: Failed to download SQLite3.
    exit /b 1
)

echo Extracting SQLite3...
powershell -Command "Expand-Archive -Path '%ZIP_FILE%' -DestinationPath '%DEST_DIR%' -Force"

echo Moving files to %DEST_DIR%...
for /d %%D in ("%DEST_DIR%\sqlite-amalgamation-*") do (
    xcopy /y /e "%%D\*.*" "%DEST_DIR%\"
    rmdir /s /q "%%D"
)

echo Cleaning up...
del "%ZIP_FILE%"

echo SQLite3 dependencies downloaded successfully in %DEST_DIR%.
