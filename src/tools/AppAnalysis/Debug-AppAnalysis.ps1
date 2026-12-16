# Copyright (c) Microsoft Corporation. All rights reserved.
# Licensed under the MIT License. See LICENSE in the project root for license information.

param(
    [Parameter(Mandatory, Position = 0)]
    [string]$TracePath,

    [ValidateSet('Debug', 'DebugFinal', 'Release', 'ReleaseFinal')]
    [string]$Configuration = 'Debug',

    [string]$DebuggerPath
)

$ErrorActionPreference = 'Stop'
$trace = Get-Item -LiteralPath $TracePath
if ($trace.PSIsContainer -or $trace.Extension -ne '.etl') {
    throw "Expected an ETL file at '$TracePath'."
}

$repository = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\..\..')).Path
$toolPath = Join-Path $repository "artifacts\winui\x64\$Configuration\bin\AppAnalysis\AppAnalysisTool.exe"
if (!(Test-Path -LiteralPath $toolPath -PathType Leaf)) {
    throw "Build AppAnalysisTool.vcxproj for $Configuration|x64 first. Expected '$toolPath'."
}

if ($DebuggerPath) {
    $debugger = Get-Command -Name $DebuggerPath -CommandType Application
} else {
    $debugger = Get-Command WinDbgX.exe, WinDbg.exe -CommandType Application -ErrorAction SilentlyContinue |
        Select-Object -First 1
    if (!$debugger) {
        throw 'Install WinDbg or pass its executable path with -DebuggerPath.'
    }
}

& $debugger.Source $toolPath -start $trace.FullName
exit $LASTEXITCODE
