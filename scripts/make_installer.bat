@echo off
rem ============================================================
rem  Build PromDock.exe, then build the installer with Inno Setup.
rem  Run from "x64 Native Tools Command Prompt for VS" or just
rem  double-click (scripts\build.bat finds Visual Studio by itself).
rem  Inno Setup 6 is required: https://jrsoftware.org/isdl.php
rem ============================================================
setlocal
cd /d "%~dp0.."
set "RC=0"
set "OUTDIR=%CD%\output"

rem --- build.bat の最後の pause を抑止 (こちらで最後に1回だけ待つ) ---
set "NOPAUSE=1"
call scripts\build.bat
if errorlevel 1 (
  set "RC=1"
  goto :done
)

set "ISCC="
for %%D in ("%ProgramFiles(x86)%\Inno Setup 6" "%ProgramFiles%\Inno Setup 6" "%LocalAppData%\Programs\Inno Setup 6" "%ProgramFiles(x86)%\Inno Setup 7" "%ProgramFiles%\Inno Setup 7" "%LocalAppData%\Programs\Inno Setup 7") do (
  if not defined ISCC if exist "%%~D\ISCC.exe" set "ISCC=%%~D\ISCC.exe"
)
if not defined ISCC (
  echo.
  echo [ERROR] Inno Setup was not found. Please install Inno Setup 6:
  echo         https://jrsoftware.org/isdl.php
  set "RC=1"
  goto :done
)

if not exist build\PromDock.exe (
  echo [ERROR] build\PromDock.exe not found.
  set "RC=1"
  goto :done
)
if not exist installer\PromDock.iss (
  echo [ERROR] installer\PromDock.iss not found.
  set "RC=1"
  goto :done
)

for /f "tokens=3" %%V in ('findstr /b /c:"#define MyAppVersion" installer\PromDock.iss') do set "APPVER=%%~V"
if not defined APPVER (
  echo [ERROR] MyAppVersion was not found in installer\PromDock.iss.
  set "RC=1"
  goto :done
)
if not exist "%OUTDIR%" mkdir "%OUTDIR%"
if errorlevel 1 (
  echo [ERROR] Could not create output folder: "%OUTDIR%"
  set "RC=1"
  goto :done
)

rem --- resources\promdock.ico があればインストーラーのアイコンにも使う (無くてもOK) ---
set "ISARGS=/Q"
if exist resources\promdock.ico set "ISARGS=%ISARGS% /DUseIcon"

"%ISCC%" %ISARGS% /O"%OUTDIR%" installer\PromDock.iss
if errorlevel 1 (
  echo.
  echo [ERROR] Installer build failed.
  set "RC=1"
  goto :done
)
if not exist "%OUTDIR%\PromDock_Setup_%APPVER%.exe" (
  echo.
  echo [ERROR] Installer was not created: "%OUTDIR%\PromDock_Setup_%APPVER%.exe"
  set "RC=1"
  goto :done
)
echo.
echo Installer OK: "%OUTDIR%\PromDock_Setup_%APPVER%.exe"

:done
rem --- keep the window open when launched by double-click ---
echo %cmdcmdline% | find /i "/c" >nul
if not errorlevel 1 pause
endlocal & exit /b %RC%
