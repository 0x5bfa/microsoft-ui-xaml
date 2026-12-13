# Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#Requires -Version 7.4
[CmdletBinding()]
param(
    [Parameter(Mandatory)] [string] $Snapshot,
    [Parameter(Mandatory)] [string] $ProductRoot,
    [Parameter(Mandatory)] [string] $Destination
)
# Run only when archiving a reference build. Consumers need no product tree.
$ErrorActionPreference = 'Stop'
$manifest = Get-Content -LiteralPath "$Snapshot\product.json" -Raw | ConvertFrom-Json
if ($manifest.Channel -notin 'Preview','Final' -or $manifest.Machine -ne 'Amd64' -or
    $manifest.Revision -notmatch '^[a-f0-9]{40}$') { throw 'Invalid reference identity' }
$folder = Join-Path $Destination "$($manifest.Revision)\$($manifest.Channel)"
if (Test-Path -LiteralPath $folder) { throw "Use a new archive directory: $folder" }
[void][IO.Directory]::CreateDirectory("$folder\themes\System")
function Copy-ReferenceFile($item, [string]$prefix) {
    $path = $item.Path
    if ($path -match '(^|[\\/])\.\.([\\/]|$)|:|^[\\/]') { throw "Invalid snapshot path: $path" }
    $target = "$folder\$prefix$path"
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($target))
    Copy-Item -LiteralPath "$Snapshot\$prefix$path" -Destination $target
    if ((Get-FileHash -LiteralPath $target).Hash -cne $item.Sha256) { throw "Hash mismatch for $path" }
}
foreach ($item in $manifest.Inputs) {
    if ($item.Path -eq 'test-registrations.xml' -or $item.Path.EndsWith('.winmd')) { Copy-ReferenceFile $item '' }
}
foreach ($item in $manifest.Files) {
    if ($item.Path -like 'runtimes/win10-x64/native/*' -or $item.Path.EndsWith('.winmd')) {
        Copy-ReferenceFile $item 'layout\'
    }
}
$objects = "$ProductRoot\BuildOutput\obj\amd64chk"
$themes = "$objects\src\controls\dll\generated\Themes"
$system = "$objects\dxaml\xcp\dxaml\themes\autogen"
$files = @('themeresources','generic','themeresources_perf2026','generic_perf2026')
if ($manifest.Channel -eq 'Preview') { $files += 'compact_themeresources' }
$hashes = [ordered]@{}
foreach ($name in $files) {
    Copy-Item -LiteralPath "$themes\$name.xbf" -Destination "$folder\themes"
    $hashes[$name] = (Get-FileHash -LiteralPath "$themes\$name.xbf").Hash
}
foreach ($name in 'ThemeResources','Styles') {
    Copy-Item -LiteralPath "$system\$name.xbf" -Destination "$folder\themes\System"
    $hashes["System/$name"] = (Get-FileHash -LiteralPath "$system\$name.xbf").Hash
}
$hashes | ConvertTo-Json | Set-Content "$folder\themes.json"
Copy-Item -LiteralPath "$Snapshot\product.json" -Destination $folder
"Reference bundle: $folder"
