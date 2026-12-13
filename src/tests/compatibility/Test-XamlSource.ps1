# Copyright (c) Microsoft Corporation. All rights reserved.
# Licensed under the MIT License. See LICENSE in the project root for license information.
#requires -Version 7.2

$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/../../..").Path
Import-Module "$root/eng/scripts/XamlSource.psm1" -Force

function Assert-SourceError([scriptblock]$Action, [string]$Expected) {
    try { $null = & $Action } catch {
        if ($_.Exception.Message -notmatch $Expected) { throw }
        return
    }
    throw "Expected an error matching $Expected"
}

$baseline = Get-XamlSourceSnapshot $root
if (!$baseline.Allocations.Count) { throw 'Expected the existing split allocation inventory' }
$snapshot = $baseline | ConvertTo-Json -Depth 8 | ConvertFrom-Json -Depth 8
Compare-XamlSourceSnapshot $baseline $snapshot

$entry = $snapshot.Tables.XbfType[540]
$entry.Id = 541
Assert-SourceError { Compare-XamlSourceSnapshot $baseline $snapshot } 'XbfType #540 Button'
$entry.Id = 540
$entry = $snapshot.Tables.XbfProperty[1156]
$entry.Target = 'FrameworkElement_Width'
Assert-SourceError { Compare-XamlSourceSnapshot $baseline $snapshot } 'XbfProperty #1156 Button_Flyout'
$entry.Target = 'Button_Flyout'
$deleted = $snapshot.Tables.XbfType | Where-Object Name -Like '*_Deleted*' | Select-Object -First 1
$originalName = $deleted.Name
$deleted.Name = 'NewType'
Assert-SourceError { Compare-XamlSourceSnapshot $baseline $snapshot } 'XbfType #\d+ .*_Deleted'
$deleted.Name = $originalName

$header = 'enum class StableEventIndex: UINT16 { Old = 0, };'
$mapping = 'KnownEventIndex c_aStableEventToKnownEvent[StableEventCount] = { KnownEventIndex::Old, };'
Assert-SourceError { Read-XamlStableTable Event 'New,Old,0' $header $mapping } 'Event #0 New'
Assert-SourceError { Read-XamlStableTable Event 'Old,New,0' $header $mapping } 'Event #0 Old'
Assert-SourceError { Read-XamlStableTable EtwMethod @('A,A,0','B,B,0') } 'EtwMethod #0 B'
$snapshot.Tables.EtwMethod += [pscustomobject]@{ Id = 882; Name = 'NewMethod'; Target = 'NewMethod' }
Compare-XamlSourceSnapshot $baseline $snapshot
$snapshot.Tables.EtwMethod[130].Id = 130
Assert-SourceError { Compare-XamlSourceSnapshot $baseline $snapshot } 'EtwMethod #131'
$snapshot.Tables.EtwMethod[130].Id = 131
$pair = $snapshot.Allocations[0]
$pair.AllocationSites += 'file.cpp:4'
Assert-SourceError { Compare-XamlSourceSnapshot $baseline $snapshot } 'New split implementation .*file.cpp:4'
$snapshot.Allocations = @($snapshot.Allocations | Select-Object -Skip 1)
$result = @(Compare-XamlSourceSnapshot $baseline $snapshot)
if ($result.Count -ne 1 -or $result[0] -notlike 'Removed *') { throw 'Missing allocation removal report' }

'Source compatibility tests passed.'
