@echo off
chcp 65001 >nul
setlocal
set "HERE=%~dp0"

where py >nul 2>nul
if %errorlevel%==0 (
    set "PY=py -3"
) else (
    set "PY=python"
)

%PY% -m pip install -r "%HERE%requirements.txt"
if errorlevel 1 (
    echo.
    echo ????????????? Python 3???? Add Python to PATH?
    pause
    exit /b 1
)

set "PORT=COM6"
set /p "PORT=Port (Enter = COM6): "
if "%PORT%"=="" set "PORT=COM6"

%PY% "%HERE%dashboard.py" -p "%PORT%"
pause
