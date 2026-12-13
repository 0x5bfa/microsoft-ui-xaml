# Copyright (c) Microsoft Corporation.
# Licensed under the MIT License.

# Puts a time limit on a te.exe run. If te.exe is still running when the limit expires, the TAEF processes started
# since the watchdog was armed are dumped and then ended, so a TAEF host that never exits costs one work item instead
# of holding the whole pipeline job until its timeout.
#
# A dump includes the process's memory only if Windows Error Reporting is set to write full crash dumps of that process
# (its LocalDumps DumpType is 2). Otherwise, including when the setting can't be read, it's a mini dump: stacks plus
# handle, module and thread information, but no other memory. This keeps secrets out of uploaded dumps: while the
# System Composition tests run, the test host holds a token, and RunTestPassSliceOnBuildAgent.ps1 limits its crash
# dumps to mini dumps.
#
# Dot-source this script for Start-TaefHangWatchdog, Stop-TaefHangWatchdog, and Invoke-BoundedCommand. The watchdog also
# runs it in a 32-bit PowerShell, with -DumpProcessId, -DumpPath and -DumpFullMemory, to dump 32-bit processes: a 64-bit
# process can only write 64-bit dumps of them, which lose their x86 context.

[CmdletBinding()]
param(
    [int]$DumpProcessId = 0,
    [string]$DumpPath,
    [switch]$DumpFullMemory
)

if (-not ('WinUITestInfra.TaefHangWatchdog' -as [type]))
{
    Add-Type -LiteralPath (Join-Path $PSScriptRoot 'WinUI.Helix.dll') -ErrorAction Stop
}

if ($DumpProcessId -ne 0)
{
    $dumpError = [WinUITestInfra.TaefHangWatchdog]::WriteDump($DumpProcessId, $DumpPath, $DumpFullMemory.IsPresent)
    if ($dumpError)
    {
        Write-Output $dumpError
        exit 1
    }

    exit 0
}

# The TAEF processes a hung run is waiting on: te.exe and the test hosts it starts.
$TaefHangWatchdogProcessNames = @('te', 'TE.ProcessHost*', 'TaefHostApp*')
$TaefHangWatchdogScriptPath = $PSCommandPath

function Start-TaefHangWatchdog
{
    param(
        [Parameter(Mandatory = $true)]
        [double]$TimeoutMinutes,

        [Parameter(Mandatory = $true)]
        [string]$DumpFolder,

        [string[]]$ProcessNames = $TaefHangWatchdogProcessNames,

        # Where Windows Error Reporting's crash dump settings are read from. Only tests change these.
        [Microsoft.Win32.RegistryHive]$RegistryHive = [Microsoft.Win32.RegistryHive]::LocalMachine,

        [string]$LocalDumpsRegistryPath = 'Software\Microsoft\Windows\Windows Error Reporting\LocalDumps',

        # How long to let te.exe finish logging and exit on its own after its hosts are ended.
        [int]$TeGraceMilliseconds = 30000
    )

    [WinUITestInfra.TaefHangWatchdog]::Arm($TimeoutMinutes, $DumpFolder, $ProcessNames, $TaefHangWatchdogScriptPath,
        $RegistryHive, $LocalDumpsRegistryPath, $TeGraceMilliseconds)
}

# Stops the watchdog. Returns what it did if it fired; otherwise returns nothing.
function Stop-TaefHangWatchdog
{
    [WinUITestInfra.TaefHangWatchdog]::Disarm()
}

# Runs a command while teeing stdout/stderr live without letting an orphaned child process holding an inherited pipe
# handle block past the command's exit, and optionally bounds total execution time.
function Invoke-BoundedCommand
{
    param(
        [Parameter(Mandatory = $true)]
        [string]$FilePath,

        [string]$Arguments = '',

        [string]$WorkingDirectory = (Get-Location).ProviderPath,

        [string]$LogFilePath = $null,

        [switch]$AppendLog,

        [switch]$MergeStdErr,

        [switch]$NoEchoToConsole,

        [switch]$CaptureOutput,

        [double]$TimeoutSeconds = 0,

        [double]$PipeDrainTimeoutSeconds = 5,

        [switch]$StopWatchdogOnExit
    )

    $resolvedWorkingDir = if ($WorkingDirectory) { $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($WorkingDirectory) } else { $null }
    $resolvedLogPath = if ($LogFilePath) { $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($LogFilePath) } else { $null }

    [WinUITestInfra.BoundedCommandRunner]::Run(
        $FilePath,
        $Arguments,
        $resolvedWorkingDir,
        $resolvedLogPath,
        $AppendLog.IsPresent,
        $MergeStdErr.IsPresent,
        (-not $NoEchoToConsole.IsPresent),
        $CaptureOutput.IsPresent,
        $TimeoutSeconds,
        $PipeDrainTimeoutSeconds,
        $StopWatchdogOnExit.IsPresent)
}
