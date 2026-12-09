@echo off
setlocal EnableExtensions
cd /d "%~dp0"
set "VER=1.1.0"

set "VSW=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSW%" (
    echo vswhere not found. Install "Build Tools for Visual Studio" with the C++ workload.
    exit /b 1
)
set "VS="
for /f "usebackq delims=" %%i in (`call "%VSW%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS (
    echo No MSVC toolset found.
    exit /b 1
)
rem VS 2026 Build Tools print a harmless "vswhere.exe is not recognized" here; the exit code is what counts
call "%VS%\VC\Auxiliary\Build\vcvarsall.bat" x86 >nul 2>&1 || exit /b 1

if exist build rd /s /q build
md build

rem 32-bit dll, static C runtime (no Visual C++ redistributable needed)
set "SRC=main iat cmdline borderless crt crt_menu fullscreen dsound_proxy"
set "CFILES=" & set "OBJS="
for %%f in (%SRC%) do call set "CFILES=%%CFILES%% src\%%f.c" & call set "OBJS=%%OBJS%% build\%%f.obj"

cl /nologo /c /O1 /Oi /W3 /MT /GS- /DNDEBUG /D_CRT_SECURE_NO_WARNINGS /Fobuild\ %CFILES% || exit /b 1
rc /nologo /fo build\panorama.res src\panorama.rc || exit /b 1
link /nologo /DLL /DEF:src\dsound_proxy.def /OUT:build\dsound.dll /OPT:REF /OPT:ICF /RELEASE ^
    %OBJS% build\panorama.res kernel32.lib user32.lib gdi32.lib dxguid.lib || exit /b 1

rem package: README.txt + LICENSE.txt + an Apps folder to drag into the game folder
set "PKG=build\SC4-Panorama-%VER%"
md "%PKG%\Apps"
copy /y build\dsound.dll "%PKG%\Apps\" >nul || exit /b 1
copy /y package\sc4panorama.ini "%PKG%\Apps\" >nul || exit /b 1
copy /y package\README.txt "%PKG%\" >nul || exit /b 1
copy /y LICENSE "%PKG%\LICENSE.txt" >nul || exit /b 1
rem make_zip.ps1: forward-slash paths and UTC timestamps (see the script header)
powershell -NoProfile -ExecutionPolicy Bypass -File make_zip.ps1 "%PKG%" "build\SC4-Panorama-%VER%.zip" || exit /b 1

echo.
echo build\dsound.dll
echo build\SC4-Panorama-%VER%.zip
