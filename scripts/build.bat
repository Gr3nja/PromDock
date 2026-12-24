@echo off
rem ============================================================
rem  PromDock build script (MSVC)
rem    scripts\build.bat        : build -> build\PromDock.exe
rem    scripts\build.bat run    : build and launch
rem
rem  Works in any of these situations:
rem    1) Run inside "x64 Native Tools Command Prompt for VS"
rem       (cl.exe is already on PATH -> compiles right away)
rem    2) Double-click / plain cmd: Visual Studio or Build Tools is
rem       located automatically (vswhere, then common install paths)
rem  Run from the repository root or by double-clicking this script.
rem
rem  NOPAUSE: set NOPAUSE=1 before calling to skip the final pause
rem           (make_installer.bat does this)
rem ============================================================
setlocal
cd /d "%~dp0.."

set "SRC=src\promdock.c"
set "RC=0"
set "VCVARS="

if not exist "%SRC%" (
    echo [ERROR] %SRC% not found.
    set "RC=1"
    goto :done
)
if not exist "src\launcher.c" (
    echo [ERROR] src\launcher.c not found.
    set "RC=1"
    goto :done
)
if not exist "src\setting.c" (
    echo [ERROR] src\setting.c not found.
    set "RC=1"
    goto :done
)
if not exist "src\localization.c" (
    echo [ERROR] src\localization.c not found.
    set "RC=1"
    goto :done
)
if not exist "src\searchbar.c" (
    echo [ERROR] src\searchbar.c not found.
    set "RC=1"
    goto :done
)
if not exist "src\photoframe.c" (
    echo [ERROR] src\photoframe.c not found.
    set "RC=1"
    goto :done
)
if not exist "src\clock.c" (
    echo [ERROR] src\clock.c not found.
    set "RC=1"
    goto :done
)
if not exist "src\weather.c" (
    echo [ERROR] src\weather.c not found.
    set "RC=1"
    goto :done
)
if not exist "src\wallpaper.c" (
    echo [ERROR] src\wallpaper.c not found.
    set "RC=1"
    goto :done
)
if not exist "src\sysmon.c" (
    echo [ERROR] src\sysmon.c not found.
    set "RC=1"
    goto :done
)
if not exist "src\notice.c" (
    echo [ERROR] src\notice.c not found.
    set "RC=1"
    goto :done
)
if not exist "src\memo.c" (
    echo [ERROR] src\memo.c not found.
    set "RC=1"
    goto :done
)
if not exist "src\viewfolder.c" (
    echo [ERROR] src\viewfolder.c not found.
    set "RC=1"
    goto :done
)
if not exist "src\currency.c" (
    echo [ERROR] src\currency.c not found.
    set "RC=1"
    goto :done
)
if not exist "src\stock.c" (
    echo [ERROR] src\stock.c not found.
    set "RC=1"
    goto :done
)
if not exist "src\news.c" (
    echo [ERROR] src\news.c not found.
    set "RC=1"
    goto :done
)
if not exist "src\github.c" (
    echo [ERROR] src\github.c not found.
    set "RC=1"
    goto :done
)
if not exist "src\github_parse.c" (
    echo [ERROR] src\github_parse.c not found.
    set "RC=1"
    goto :done
)
if not exist "src\calendar.c" (
    echo [ERROR] src\calendar.c not found.
    set "RC=1"
    goto :done
)
if not exist "src\widget_style.c" (
    echo [ERROR] src\widget_style.c not found.
    set "RC=1"
    goto :done
)

rem --- 1) already in a developer prompt? ---
where cl >nul 2>nul
if not errorlevel 1 goto :compile

rem --- 2) find vcvars64.bat ---
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
call :vsw -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if not defined VCVARS call :vsw -latest -products * -property installationPath
if not defined VCVARS call :scanroot "%ProgramFiles%"
if not defined VCVARS call :scanroot "%ProgramFiles(x86)%"
if not defined VCVARS goto :novs

echo Using: %VCVARS%
call "%VCVARS%" >nul
where cl >nul 2>nul
if errorlevel 1 goto :novs
goto :compile

:novs
echo [ERROR] MSVC (cl.exe) was not found.
echo.
echo   Easiest fix: open "x64 Native Tools Command Prompt for VS" from the
echo   Start menu, then run scripts\build.bat from the repository root.
echo.
echo   If that prompt is not in the Start menu, install "Visual Studio Build
echo   Tools" (or Visual Studio) with the "Desktop development with C++"
echo   workload.
echo.
if exist "%VSWHERE%" (echo   [info] vswhere: found) else echo   [info] vswhere: NOT found
set "RC=1"
goto :done

:compile
if not exist build mkdir build

rem --- a running PromDock locks the exe, so close it first ---
taskkill /f /im PromDock.exe >nul 2>nul

rem --- Embed the application icon when the resource files are available ---
set "RES="
if exist "resources\promdock.ico" if exist "resources\promdock.rc" (
    rc /nologo /fo build\promdock.res resources\promdock.rc
    if errorlevel 1 (
        echo [ERROR] Icon resource compile failed.
        set "RC=1"
        goto :done
    )
    set "RES=build\promdock.res"
) else (
    echo [info] Icon resource files not found - building with the built-in icon.
)

echo Building PromDock ...
cl /nologo /O2 /W3 /utf-8 /Fobuild\ /Febuild\PromDock.exe "%SRC%" src\launcher.c src\setting.c src\localization.c src\updater.c src\searchbar.c src\photoframe.c src\clock.c src\weather.c src\wallpaper.c src\sysmon.c src\notice.c src\memo.c src\viewfolder.c src\currency.c src\stock.c src\news.c src\github.c src\github_parse.c src\calendar.c src\widget_style.c src/widget_snap.c %RES% /link /SUBSYSTEM:WINDOWS
if errorlevel 1 (
    echo.
    echo [ERROR] Build failed.
    set "RC=1"
    goto :done
)

copy /y "LICENSE" "build\LICENSE.txt" >nul
if errorlevel 1 (
    echo.
    echo [ERROR] LICENSE could not be copied to build\LICENSE.txt.
    set "RC=1"
    goto :done
)

echo.
echo [OK] build\PromDock.exe
if /i "%~1"=="run" start "" "build\PromDock.exe"

:done
rem --- keep the window open when launched by double-click (skipped if NOPAUSE is set) ---
echo %cmdcmdline% | find /i "/c" >nul
if not errorlevel 1 if not defined NOPAUSE pause
endlocal & exit /b %RC%

rem ------------------------------------------------------------
rem  :vsw  <vswhere args>  -> sets VCVARS if an install is found
:vsw
if not exist "%VSWHERE%" exit /b
for /f "usebackq delims=" %%i in (`"%VSWHERE%" %*`) do if exist "%%i\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%%i\VC\Auxiliary\Build\vcvars64.bat"
exit /b

rem  :scanroot  <ProgramFiles dir>  -> sets VCVARS from common paths (newest first)
:scanroot
for %%Y in (18 2026 2022 2019 2017) do for %%E in (Enterprise Professional Community BuildTools Preview) do if not defined VCVARS if exist "%~1\Microsoft Visual Studio\%%Y\%%E\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%~1\Microsoft Visual Studio\%%Y\%%E\VC\Auxiliary\Build\vcvars64.bat"
exit /b