@echo off
setlocal
set "_componentVersion=3.0.0-dev"

:parseArgs
if "%~1"=="" goto pack
if "%~1"=="/?" goto help
if /i "%~1"=="/version" (
    if "%~2"=="" goto invalid
    set "_componentVersion=%~2"
    shift /1
    shift /1
    goto parseArgs
)
:invalid
echo Invalid argument: %1 1>&2
exit /b 2

:pack
if not defined Configuration set "Configuration=Debug"
if not defined BuildPlatform set "BuildPlatform=x64"
for %%i in ("%~dp0..\..\artifacts\package-store") do set "_feed=%%~fi"
msbuild "%~dp0WinUI.proj" /t:PackComponent "/p:Configuration=%Configuration%" "/p:Platform=%BuildPlatform%" "/p:WinUIComponentVersion=%_componentVersion%" "/p:ComponentOutput=%_feed%"
exit /b %errorlevel%

:help
echo Builds the local WinUI component package from existing WinUI.slnx outputs.
echo Run from a Visual Studio developer prompt. Defaults to Debug and x64.
echo Usage: eng\packaging\pack.component.cmd [/version VERSION]
echo Packages are written to artifacts\package-store.
exit /b 0
