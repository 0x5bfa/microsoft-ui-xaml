@echo off
setlocal DisableDelayedExpansion
rem Preserve the original TAEF command line (including quotes, spaces and operators).
if not defined HELIX_CORRELATION_PAYLOAD exit /b 2
set "argsFile=%CD%\taef-%RANDOM%-%RANDOM%.txt"
> "%argsFile%" echo(%*
if not exist "%argsFile%" exit /b 1
powershell.exe -NoProfile -NonInteractive -ExecutionPolicy RemoteSigned -File "%HELIX_CORRELATION_PAYLOAD%\RunHelixWorkItem.ps1" -ArgsFile "%argsFile%"
set "runExitCode=%ERRORLEVEL%"
if exist "%argsFile%" del /q "%argsFile%"
exit /b %runExitCode%
