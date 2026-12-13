@echo off
setlocal
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSRoot=%%i"
if not defined VSRoot (
    echo Visual Studio with Desktop development with C++ is required. 1>&2
    exit /b 1
)
"%VSRoot%\MSBuild\Current\Bin\amd64\MSBuild.exe" "%~dp0WinUI.slnx" /restore %*
exit /b %errorlevel%
