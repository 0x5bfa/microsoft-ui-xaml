# Copyright (c) Microsoft Corporation. All rights reserved.
# Licensed under the MIT License. See LICENSE in the project root for license information.
#requires -Version 7.2

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

# Validate the checked-in outputs as well as the inputs. A consistent regeneration
# can still change the ABI, so callers also compare to an independent snapshot.
function Read-XamlStableTable {
    param([string]$Table, [string[]]$Rows, [string]$Header, [string]$Mapping)

    if (!$Rows.Count) { throw "$Table is empty" }
    if ($Table -ne 'EtwMethod') {
        $kind = $Table -replace '^Xbf', ''
        $enum = [regex]::Match($Header, "(?s)enum\s+class\s+Stable$($Table)Index\s*:\s*UINT16\s*\{(.*?)\};")
        $ids = [regex]::Matches($enum.Groups[1].Value, '(\w+)\s*=\s*(\d+)\s*,')
        $array = [regex]::Match($Mapping, "(?s)\bc_aStable$($Table)ToKnown$kind\[.*?\]\s*=\s*\{(.*?)\};")
        $targets = [regex]::Matches($array.Groups[1].Value, "Known$($kind)Index::(\w+)")
        if ($ids.Count -ne $Rows.Count -or $targets.Count -ne $Rows.Count) {
            throw "$Table has $($Rows.Count) rows, $($ids.Count) enum members and $($targets.Count) mappings"
        }
    }

    $previous = -1
    $names = [Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
    for ($row = 0; $row -lt $Rows.Count; $row++) {
        if ($Rows[$row] -cnotmatch '^(\w+),(\w+),(\d+)$') {
            throw "$Table malformed row $($row + 1): $($Rows[$row])"
        }
        $name, $target, $id = $Matches[1], $Matches[2], [int]$Matches[3]
        if ($id -le $previous -or !$names.Add($name)) { throw "$Table #$id $name duplicate or unordered entry" }
        $previous = $id
        if ($Table -ne 'EtwMethod') {
            if ($id -ne $row -or $ids[$row].Groups[1].Value -cne $name -or
                [int]$ids[$row].Groups[2].Value -ne $id -or $targets[$row].Groups[1].Value -cne $target) {
                throw "$Table #$id $name -> $target disagrees with generated entry #$row $($ids[$row].Value)"
            }
        }
        [pscustomobject]@{ Id = $id; Name = $name; Target = $target }
    }
}

function Get-XamlSourceSnapshot {
    param([Parameter(Mandatory)][string]$Root)
    $head = git -C $Root rev-parse HEAD
    if ($LASTEXITCODE) { throw "Cannot determine the source revision of $Root" }
    $parser = Join-Path $Root 'dxaml/xcp/core/Parser'
    $header = Get-Content -LiteralPath "$parser/StableXbfIndexes.g.h" -Raw
    $mapping = Get-Content -LiteralPath "$parser/StableXbfIndexMapping.g.cpp" -Raw
    $tables = [ordered]@{}
    foreach ($table in 'XbfType','XbfProperty','Event','EtwMethod') {
        $path = Join-Path $Root "src/projection/indexes/Stable${table}Indexes.csv"
        if (!(Test-Path -LiteralPath $path)) {
            $path = Join-Path $Root "dxaml/xcp/tools/XCPTypesAutoGen/XamlGen/Stable${table}Indexes.g.csv"
        }
        $tables[$table] = @(Read-XamlStableTable $table (Get-Content -LiteralPath $path) $header $mapping)
    }

    $allocations = @(& "$Root/tools/Get-XamlSplitImplementations.ps1")
    [pscustomobject]@{
        Schema = 1
        Revision = $head
        Tables = [pscustomobject]$tables
        Allocations = $allocations
    }
}

function Compare-XamlSourceSnapshot {
    param([Parameter(Mandatory)]$Baseline, [Parameter(Mandatory)]$Candidate)
    if ($Baseline.Schema -ne 1 -or $Candidate.Schema -ne 1) { throw 'Unknown snapshot format' }
    foreach ($table in 'XbfType','XbfProperty','Event','EtwMethod') {
        $before = $Baseline.Tables.$table
        $after = $Candidate.Tables.$table
        if (!$before.Count) { throw "$table missing in baseline" }
        # Both snapshots are ordered by ID. Append only, even for a sparse table.
        for ($i = 0; $i -lt $before.Count; $i++) {
            $item = $before[$i]
            if ($i -ge $after.Count -or $after[$i].Id -ne $item.Id -or
                $after[$i].Name -cne $item.Name -or $after[$i].Target -cne $item.Target) {
                $found = if ($i -lt $after.Count) { "#$($after[$i].Id) $($after[$i].Name) -> $($after[$i].Target)" } else { 'missing' }
                throw "$table #$($item.Id) $($item.Name) -> $($item.Target) changed to $found"
            }
        }
    }

    # Source line numbers move when unrelated code is edited. Compare site
    # multiplicity per implementation pair and retain file:line for diagnostics.
    $remaining = [Collections.Generic.Dictionary[string,int]]::new([StringComparer]::Ordinal)
    foreach ($pair in $Baseline.Allocations) {
        $key = "$($pair.Mechanism) $($pair.NativeType) $($pair.ProjectedType)"
        $remaining.Add($key, $pair.AllocationSites.Count)
    }
    foreach ($pair in $Candidate.Allocations) {
        $key = "$($pair.Mechanism) $($pair.NativeType) $($pair.ProjectedType)"
        if (!$remaining.ContainsKey($key) -or $pair.AllocationSites.Count -gt $remaining[$key]) {
            throw "New split implementation $key at $($pair.AllocationSites -join ', ')"
        }
        $remaining[$key] -= $pair.AllocationSites.Count
    }
    foreach ($key in $remaining.Keys | Sort-Object) {
        if ($remaining[$key]) { "Removed $($remaining[$key]) site(s) for $key" }
    }
}

Export-ModuleMember -Function Read-XamlStableTable, Get-XamlSourceSnapshot, Compare-XamlSourceSnapshot
