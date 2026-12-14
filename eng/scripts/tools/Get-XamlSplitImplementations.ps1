# Copyright (c) Microsoft Corporation. All rights reserved.
# Licensed under the MIT License. See LICENSE in the project root for license information.

<#
.SYNOPSIS
Lists native and projected XAML types and the runtime object template that joins them.

.DESCRIPTION
Reports explicit template instantiations in tracked C++ sources, including generated activation,
manual allocators and clone paths. RuntimeControlObject owns its native and COM bases until final release.
The Unified templates retain separately managed subobject lifetimes.
Types with independent state kept outside these templates require a separate audit.
#>
[CmdletBinding()]
param([string]$RepoRoot = (Join-Path $PSScriptRoot '..\..\..'))

$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath $RepoRoot).Path
$metadataPath = Join-Path $root 'dxaml/xcp/components/metadata/StaticMetadata.g.cpp'
if (!(Test-Path -LiteralPath $metadataPath -PathType Leaf)) {
    throw 'Pass -RepoRoot for the archived checkout with generated legacy XAML metadata.'
}
$allocationPattern = '(UnifiedFrameworkObject|UnifiedEventArgs|RuntimeControlObject)[[:space:]]*<'
$allocationLines = git -C $root -c core.quotePath=false grep -n -E $allocationPattern -- '*.cpp' '*.h'
if ($LASTEXITCODE -gt 1) {
    throw "git grep failed with exit code $LASTEXITCODE."
}

$metadata = Get-Content -LiteralPath $metadataPath -Raw
$typePattern = '(?m)^    // (?<name>[\w.]+)\r?\n    \{\r?\n        KnownTypeIndex::(?<index>\w+), // Index name\r?\n        KnownTypeIndex::(?<base>\w+), // Base index name'
$typesByIndex = @{}
foreach ($type in [regex]::Matches($metadata, $typePattern)) {
    $typesByIndex.Add($type.Groups['index'].Value, @{
        Name = $type.Groups['name'].Value
        Base = $type.Groups['base'].Value
    })
}

$sitePattern = '^(?<file>.+?):(?<line>\d+):.*?\b(?<mechanism>UnifiedFrameworkObject|UnifiedEventArgs|RuntimeControlObject)\s*<\s*(?<native>[\w:]+)\s*,\s*(?<projected>[\w:]+(?:<[\w:]+>)?)\s*[,>]'
$sites = foreach ($line in $allocationLines) {
    if ($line -notmatch $sitePattern) {
        throw "Cannot identify the native and projected types at $line"
    }
    $projected = $Matches.projected
    $projected = $projected -replace '^ButtonWithInterface<(\w+)>$', '$1'
    if (!$projected.Contains('::')) {
        $projected = "DirectUI::$projected"
    }
    [pscustomobject]@{
        Mechanism = $Matches.mechanism -replace '^Unified', ''
        Native = $Matches.native
        Projected = $projected
        Source = "$($Matches.file):$($Matches.line)"
    }
}

$sites |
    Sort-Object Mechanism, Projected, Native, Source |
    Group-Object Mechanism, Projected, Native |
    ForEach-Object {
        $site = $_.Group[0]
        $index = ($site.Projected -split '::')[-1]
        $type = $typesByIndex[$index]

        $bases = [System.Collections.Generic.List[string]]::new()
        $base = if ($type) { $type.Base }
        while ($base -and $base -ne 'UnknownType' -and !$bases.Contains($base)) {
            $bases.Add($base)
            $base = if ($typesByIndex.ContainsKey($base)) { $typesByIndex[$base].Base }
        }

        [pscustomobject]@{
            Mechanism = $site.Mechanism
            NativeType = $site.Native
            ProjectedType = $site.Projected
            MetadataName = if ($type) { $type.Name }
            BaseTypes = $bases.ToArray()
            AllocationSites = [string[]]$_.Group.Source
        }
    }
