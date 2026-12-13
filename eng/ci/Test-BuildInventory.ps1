# Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#Requires -Version 7.4
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot\..\..").Path
$rows = Import-Csv "$root\docs\design-notes\build-inventory.csv"
$entries = @{}
foreach ($row in $rows) {
    if ($entries.ContainsKey($row.Path) -or !$row.CallSites -or !$row.Configuration -or
        !$row.Inputs -or !$row.Outputs -or !$row.Disposition) {
        throw "Duplicate or incomplete migration record for $($row.Path)"
    }
    $entries[$row.Path] = $row
}
$tracked = git -C $root ls-files '*.sln' '*.slnx' '*.ps1' '*.psm1' '*.bat' '*.cmd' '*.sh' '*.py' '*.js' '*.pl' '*.vbs'
if ($LASTEXITCODE) { throw 'Cannot enumerate parent repository' }
foreach ($path in $tracked) {
    if (!$entries.ContainsKey($path)) { throw "Missing migration record for $path" }
}
"Verified $($tracked.Count) tracked solutions and scripts against $($rows.Count) records."
