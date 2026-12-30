@echo off
chcp 65001 >nul
cd /d "%~dp0"
if not exist "hotel_system.exe" (
    echo hotel_system.exe not found. Please compile first.
    pause
    exit /b 1
)
hotel_system.exe
pause
