@echo off
setlocal

if "%~1"=="" (
    msbuild "%~dp0..\..\..\WinUI.slnx" /restore /p:Platform=x86 /p:ExperimentalClang=true /m
) else (
    msbuild /p:ExperimentalClang=true /m %*
)
exit /b %errorlevel%
