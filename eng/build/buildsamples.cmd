@rem Copyright (c) Microsoft Corporation.
@rem Licensed under the MIT License.
@echo off
if not "%winui_echo%" == "" @echo on
setlocal enabledelayedexpansion enableextensions
for %%i in ("%~dp0..\..") do set "reporoot=%%~fi"

set _samplesFake=
set _scriptArgs=%*
if "%~1"=="/fake" (
    set _samplesFake=1
    set _scriptArgs=%2 %3 %4 %5 %6 %7 %8 %9
)

REM This script uses the VS16.8 build tools installed with the repository, or if running in 16.8 command prompt
REM will just use that

REM Build the packaged C++ samples through their packaging project.
REM Publish the single-project C# MSIX app to emit its package.
call :buildSamplesSolution "%reporoot%\src\samples\apps\WinUICsDesktopSampleApp\WinUICsDesktopSampleApp\WinUICsDesktopSampleApp\WinUICsDesktopSampleApp.csproj" /m /t:Publish
if ERRORLEVEL 1 goto:eof

call :buildSamplesSolution "%reporoot%\src\samples\apps\WinUICsDesktopSampleApp\WinUICsUnitTestApp\WinUICsUnitTestApp.csproj"
if ERRORLEVEL 1 goto:eof
call :buildSamplesSolution "%reporoot%\src\samples\apps\WinUICppDesktopSampleApp\WinUICppDesktopSampleApp\WinUICppDesktopSampleApp (Package)\WinUICppDesktopSampleApp (Package).wapproj"
if ERRORLEVEL 1 goto:eof
call :buildSamplesSolution "%reporoot%\src\samples\apps\WinUICppIsland2SampleApp\WinUICppIsland2SampleApp.Package\WinUICppIsland2SampleApp.Package.wapproj"
if ERRORLEVEL 1 goto:eof
call :buildSamplesSolution "%reporoot%\src\samples\apps\WinUICppIslandsSampleApp\WinUICppIslandsSampleApp.Package\WinUICppIslandsSampleApp.Package.wapproj"
if ERRORLEVEL 1 goto:eof
call :buildSamplesSolution "%reporoot%\src\samples\apps\WinUICsIslandsSampleApp\WinUICsIslandsSampleApp\WinUICsIslandsSampleApp.csproj" /m
if ERRORLEVEL 1 goto:eof
call :buildSamplesSolution "%reporoot%\src\samples\apps\DisableXamlGeneratedMain\Cpp\DisableXamlGeneratedMainCpp.vcxproj"
if ERRORLEVEL 1 goto:eof

call :buildSamplesSolution "%reporoot%\src\samples\apps\DisableXamlGeneratedMain\CppNoCtor\DisableXamlGeneratedMainNoCtorCpp.vcxproj"
if ERRORLEVEL 1 goto:eof
REM Publish the C# single-project MSIX samples to emit their packages.
call :buildSamplesSolution "%reporoot%\src\samples\apps\DisableXamlGeneratedMain\Cs\DisableXamlGeneratedMainCs.csproj" /t:Publish /p:PublishProfile=win-%BUILDPLATFORM%.pubxml
if ERRORLEVEL 1 goto:eof
call :buildSamplesSolution "%reporoot%\src\samples\apps\DisableXamlGeneratedMain\CsNoCtor\DisableXamlGeneratedMainNoCtorCs.csproj" /t:Publish /p:PublishProfile=win-%BUILDPLATFORM%.pubxml
if ERRORLEVEL 1 goto:eof
if "%Configuration%"=="Release" (
    REM PublishAot must be specified at restore, as it conditionally generates nuget.g.* imports
    set _publishAot=/p:PublishAot=true
)
call :buildSamplesSolution "%reporoot%\src\samples\apps\WinUIGallery\WinUIGallery.slnx" /m /p:PublishProfile=win-%BUILDPLATFORM%.pubxml /t:Publish %_publishAot%
if ERRORLEVEL 1 goto:eof
call :buildSamplesSolution "%reporoot%\src\samples\apps\WinUIDesktop\NativeDX12DesktopSample.Package\NativeDX12DesktopSample.Package.wapproj"
if ERRORLEVEL 1 goto:eof
REM Match CI (WinUI-BuildSampleApps-Steps.yml): the WinUIDetails package pinned for public builds does not include Charts.
if /i "%IsInternalWinUIBuild%"=="true" (
    call :buildSamplesSolution "%reporoot%\src\samples\apps\ChartApp\ChartAppCppUnpackaged\ChartAppCppUnpackaged.vcxproj"
    if ERRORLEVEL 1 goto:eof

    call :buildSamplesSolution "%reporoot%\src\samples\apps\ChartApp\ChartAppCppPackaged\ChartAppCppPackaged.vcxproj"
    if ERRORLEVEL 1 goto:eof
    call :buildSamplesSolution "%reporoot%\src\samples\apps\ChartApp\ChartAppCsUnpackaged\ChartAppCsUnpackaged.csproj" /t:Publish /p:PublishProfile=win-%BUILDPLATFORM%.pubxml
    if ERRORLEVEL 1 goto:eof
    REM The C# packaged Chart app is a single-project MSIX app, so it only emits its .msix when published.
    call :buildSamplesSolution "%reporoot%\src\samples\apps\ChartApp\ChartAppCsPackaged\ChartAppCsPackaged.csproj" /t:Publish /p:PublishProfile=win-%BUILDPLATFORM%.pubxml
    if ERRORLEVEL 1 goto:eof
) else (
    echo Skipping ChartApp: the WinUIDetails package pinned for public builds does not include Charts.
)
call :buildSamplesSolution "%reporoot%\src\samples\apps\TableViewSampleApp\TableViewSampleApp.csproj"
if ERRORLEVEL 1 goto:eof
call :buildSamplesSolution "%reporoot%\src\samples\apps\TableViewApp\TableViewAppCppUnpackaged\TableViewAppCppUnpackaged.vcxproj"
if ERRORLEVEL 1 goto:eof

call :buildSamplesSolution "%reporoot%\src\samples\apps\TableViewApp\TableViewAppCppPackaged\TableViewAppCppPackaged.vcxproj"
if ERRORLEVEL 1 goto:eof
call :buildSamplesSolution "%reporoot%\src\samples\apps\TableViewApp\TableViewAppCsUnpackaged\TableViewAppCsUnpackaged.csproj" /t:Publish /p:PublishProfile=win-%BUILDPLATFORM%.pubxml
if ERRORLEVEL 1 goto:eof
REM The C# packaged TableView app is a single-project MSIX app, so it only emits its .msix when published.
call :buildSamplesSolution "%reporoot%\src\samples\apps\TableViewApp\TableViewAppCsPackaged\TableViewAppCsPackaged.csproj" /t:Publish /p:PublishProfile=win-%BUILDPLATFORM%.pubxml
if ERRORLEVEL 1 goto:eof

exit /b 0

:buildSamplesSolution
set "_project=%~1"
for %%i in ("%_project%") do set "_title=%%~ni"
set "_binlog=%reporoot%\BuildOutput\%_title%.%_BuildArch%%_BuildType%.binlog"
set _command=call msbuild "%_project%" /restore /bl:"%_binlog%" %_scriptArgs% %2 %3 %4 %5 %6 %7 %8 %9

if "%_samplesFake%"=="1" (
    echo +   COMMAND: !_command!
    goto :eof
)

echo %_command%
%_command%
set "_result=%ERRORLEVEL%"
if not "%_result%"=="0" (
    echo ---
    echo ERROR: build failed for "!_project!". Binlog: "!_binlog!"
)
exit /b %_result%
