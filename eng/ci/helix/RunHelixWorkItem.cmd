@echo off
setlocal DisableDelayedExpansion
rem Preserve the original TAEF command line (including quotes, spaces and operators).
if /i "%~n0"=="testmachine-prerun" goto setup
if not defined HELIX_CORRELATION_PAYLOAD exit /b 2
rem The payload also stages this launcher under the two performance entry names.
if /i "%~n0"=="RunPGOWorkitems" goto train
set "argsFile=%CD%\taef-%RANDOM%-%RANDOM%.txt"
> "%argsFile%" echo(%*
if not exist "%argsFile%" exit /b 1
powershell.exe -NoProfile -NonInteractive -ExecutionPolicy RemoteSigned -File "%HELIX_CORRELATION_PAYLOAD%\%~n0.ps1" -ArgsFile "%argsFile%"
set "runExitCode=%ERRORLEVEL%"
if exist "%argsFile%" del /q "%argsFile%"
exit /b %runExitCode%

:setup
powershell.exe -NoProfile -NonInteractive -ExecutionPolicy RemoteSigned -File "%~dp0TestPass-OneTimeMachineSetupCore.ps1" %*
exit /b %ERRORLEVEL%

:train
powershell.exe -NoProfile -NonInteractive -ExecutionPolicy RemoteSigned -File "%HELIX_CORRELATION_PAYLOAD%\RunPerfWorkItem.ps1" -PGO
exit /b %ERRORLEVEL%
