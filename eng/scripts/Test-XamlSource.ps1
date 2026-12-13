# Copyright (c) Microsoft Corporation. All rights reserved.
# Licensed under the MIT License. See LICENSE in the project root for license information.
#requires -Version 7.2
<#
.SYNOPSIS
Captures the original checkout once, or checks the working tree against that snapshot.
.EXAMPLE
./eng/scripts/Test-XamlSource.ps1 -Root C:\old -Capture artifacts/source.json
./eng/scripts/Test-XamlSource.ps1 -Baseline artifacts/source.json
#>
[CmdletBinding()]
param(
    [string]$Root = "$PSScriptRoot/../..",
    [Parameter(Mandatory, ParameterSetName='Capture')][string]$Capture,
    [Parameter(Mandatory, ParameterSetName='Compare')][string]$Baseline
)

$ErrorActionPreference = 'Stop'
Import-Module "$PSScriptRoot/XamlSource.psm1" -Force
$snapshot = Get-XamlSourceSnapshot -Root (Resolve-Path -LiteralPath $Root).Path
if ($Capture) {
    $path = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Capture)
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($path))
    $snapshot | ConvertTo-Json -Depth 8 | Out-File -LiteralPath $path -Encoding utf8NoBOM -NoClobber
} else {
    $old = Get-Content -LiteralPath $Baseline -Raw | ConvertFrom-Json -Depth 8
    Compare-XamlSourceSnapshot $old $snapshot
    "Compared against $($old.Revision)"
}
foreach ($table in $snapshot.Tables.PSObject.Properties) { "$($table.Name): $($table.Value.Count)" }
"Implementation pairs: $($snapshot.Allocations.Count) at $($snapshot.Revision)"
