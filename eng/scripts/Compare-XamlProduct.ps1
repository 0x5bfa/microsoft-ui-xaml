# Copyright (c) Microsoft Corporation. All rights reserved.
# Licensed under the MIT License. See LICENSE in the project root for license information.
#requires -Version 7.2
<#
.SYNOPSIS
Checks two archived products of the same channel and architecture. The M0/M1
comparison permits code changes, but no distribution or registration changes.
#>
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Baseline, [Parameter(Mandatory)][string]$Candidate)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

function Read-ProductRecord([string]$Root) {
    $metadata = Get-Content -LiteralPath "$Root/product.json" -Raw | ConvertFrom-Json
    if ($metadata.Schema -ne 2 -or !$metadata.Files.Count -or !$metadata.Classes -or !$metadata.Inputs.Count) {
        throw "Invalid product snapshot: $Root"
    }
    foreach ($item in $metadata.Inputs) {
        if ((Get-FileHash -LiteralPath "$Root/$($item.Path)").Hash -cne $item.Sha256) {
            throw "Incomplete or changed archive: $Root/$($item.Path)"
        }
    }
    foreach ($file in $metadata.Files) {
        if ((Get-FileHash -LiteralPath "$Root/layout/$($file.Path)").Hash -cne $file.Sha256) {
            throw "Incomplete or changed archive: $Root/$($file.Path)"
        }
    }
    $metadata
}

function Compare-ContractLines([string]$Name, [string[]]$Before, [string[]]$After) {
    for ($i = 0; $i -lt [Math]::Max($Before.Count, $After.Count); $i++) {
        $old = if ($i -lt $Before.Count) { $Before[$i] } else { '<end>' }
        $new = if ($i -lt $After.Count) { $After[$i] } else { '<end>' }
        if ($old -cne $new) { throw "$Name line $($i+1) changed from '$old' to '$new'" }
    }
}

$Baseline = (Resolve-Path -LiteralPath $Baseline).Path
$Candidate = (Resolve-Path -LiteralPath $Candidate).Path
$left = Read-ProductRecord $Baseline
$right = Read-ProductRecord $Candidate
if ($left.Channel -cne $right.Channel -or $left.Machine -cne $right.Machine) {
    throw 'Compare products of the same channel and architecture'
}
Compare-ContractLines 'Package layout' $left.Files.Path $right.Files.Path
if ($left.Inputs.Path -contains 'source.json' -or $right.Inputs.Path -contains 'source.json') {
    Import-Module "$PSScriptRoot/XamlSource.psm1" -Force
    $before = Get-Content "$Baseline/source.json" -Raw | ConvertFrom-Json -Depth 8
    $after = Get-Content "$Candidate/source.json" -Raw | ConvertFrom-Json -Depth 8
    Compare-XamlSourceSnapshot $before $after
}
foreach ($flavor in 'public','private') {
    $names = @(Get-ChildItem -LiteralPath "$Baseline/$flavor" -File -Filter '*.winmd.txt' -Name | Sort-Object)
    $other = @(Get-ChildItem -LiteralPath "$Candidate/$flavor" -File -Filter '*.winmd.txt' -Name | Sort-Object)
    if ('Microsoft.UI.Xaml.winmd.txt' -cnotin $names) { throw "Missing $flavor XAML contract" }
    Compare-ContractLines "$flavor metadata" $names $other
    foreach ($file in $names) {
        Compare-ContractLines "$flavor/$file" ([IO.File]::ReadAllLines("$Baseline/$flavor/$file")) ([IO.File]::ReadAllLines("$Candidate/$flavor/$file"))
    }
}
foreach ($file in 'exports.txt','registrations.txt') {
    Compare-ContractLines $file ([IO.File]::ReadAllLines("$Baseline/$file")) ([IO.File]::ReadAllLines("$Candidate/$file"))
}
"Verified $($left.Channel) $($left.Machine) $($left.Revision) -> $($right.Revision)"
