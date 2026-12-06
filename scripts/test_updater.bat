@echo off
setlocal
cd /d "%~dp0.."

where cl >nul 2>nul
if errorlevel 1 (
    echo [ERROR] Run this script from an x64 Native Tools Command Prompt for Visual Studio.
    exit /b 1
)

if not exist build\test mkdir build\test
cl /nologo /W3 /utf-8 /Fobuild\test\ /Febuild\test\updater_test.exe tests\updater_test.c src\localization.c /link /SUBSYSTEM:CONSOLE user32.lib gdi32.lib comdlg32.lib winhttp.lib shell32.lib
if errorlevel 1 exit /b 1

build\test\updater_test.exe
exit /b %errorlevel%
