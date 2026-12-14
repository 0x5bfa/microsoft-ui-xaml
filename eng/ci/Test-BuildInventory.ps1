# Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#Requires -Version 7.4
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot\..\..").Path
$trackedEntries = @(git -C $root -c core.quotePath=false ls-files --format='%(objectmode)%x09%(path)')
if ($LASTEXITCODE) { throw 'Cannot enumerate parent repository' }
$allowedDirectories = '.github', 'docs', 'eng', 'src'
$directories = foreach ($entry in $trackedEntries) {
    $mode, $path = $entry -split "`t", 2
    if ($mode -eq '160000' -or $path.Contains('/')) {
        ($path.Trim('"') -split '/', 2)[0]
    }
}
$unexpected = @($directories | Sort-Object -Unique | Where-Object { $_ -cnotin $allowedDirectories })
if ($unexpected.Count) { throw "Unexpected tracked root directories: $($unexpected -join ', ')" }

$rows = Import-Csv "$root\docs\design-notes\build-inventory.csv"
$entries = @{}
foreach ($row in $rows) {
    if ($entries.ContainsKey($row.Path) -or !$row.CallSites -or !$row.Configuration -or
        !$row.Inputs -or !$row.Outputs -or !$row.Disposition) {
        throw "Duplicate or incomplete migration record for $($row.Path)"
    }
    $entries[$row.Path] = $row
}
$tracked = @($trackedEntries | ForEach-Object { ($_ -split "`t", 2)[1].Trim('"') } |
    Where-Object { $_ -match '\.(sln|slnx|ps1|psm1|bat|cmd|sh|py|js|pl|vbs)$' })
foreach ($path in $tracked) {
    if (!$entries.ContainsKey($path)) { throw "Missing migration record for $path" }
}
"Verified $($tracked.Count) tracked solutions and scripts against $($rows.Count) records."
