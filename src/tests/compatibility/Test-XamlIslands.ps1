# Copyright (c) Microsoft Corporation. All rights reserved.
# Licensed under the MIT License. See LICENSE in the project root for license information.

#requires -Version 7.4
[CmdletBinding(DefaultParameterSetName='Compare')]
param(
    [Parameter(Mandatory)][string] $Snapshot,
    [Parameter(Mandatory)][string] $Client,
    [Parameter(Mandatory,ParameterSetName='Compare')][string] $Candidate,
    [Parameter(Mandatory,ParameterSetName='Baseline')][switch] $BaselineOnly,
    [ValidateSet("All","Functional","Rendering")][string] $Group = "All",
    [Parameter(Mandatory)][string] $Output
)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$Snapshot = (Resolve-Path -LiteralPath $Snapshot).Path
$Client = (Resolve-Path -LiteralPath $Client).Path
$Output = [IO.Path]::GetFullPath($Output)
if (Test-Path $Output) { throw "Use a new result directory: $Output" }
if (!$BaselineOnly) { $Candidate = (Resolve-Path "$Candidate\WinUI.Candidate.dll").Path }
$package = Get-Content "$Snapshot\product.json" -Raw | ConvertFrom-Json
if ($package.Machine -ne 'Amd64') { throw 'The client requires x64 metadata' }
$themes = "$Snapshot\themes"
$expectedThemes = Get-Content -LiteralPath "$Snapshot\themes.json" -Raw | ConvertFrom-Json -AsHashtable
$files = @('themeresources','generic','themeresources_perf2026','generic_perf2026')
if ($package.Channel -eq 'Preview') { $files += 'compact_themeresources' }
$hashes = @{}
foreach ($name in $files) { $hashes[$name] = $expectedThemes[$name] }

$system = "$themes\System"
$systemHashes = @{}
foreach ($item in 'ThemeResources','Styles') {
    $systemHashes[$item] = $expectedThemes["System/$item"]
}

function Compare-ButtonPixels([string] $Scenario, [string[]] $Lines) {
    $frames = @($Lines -cmatch '^bitmap [0-9A-F]{2496}$')
    if ($frames.Count -ne 1) { throw "Missing button frame for $Scenario" }
    $pixels = [Convert]::FromHexString($frames[0].Substring(7))
    if (!$reference.ContainsKey($Scenario)) {
        $reference[$Scenario] = $pixels
        return
    }

    # The legacy compositor samples an alpha mask. Direct2D blends the curve directly.
    # Only the four antialiased corner regions may differ by a rounding step.
    $expected = $reference[$Scenario]
    $rounded = 0
    for ($i = 0; $i -lt $pixels.Length; $i += 4) {
        $x = ($i / 4) % 24
        $y = [Math]::Floor($i / 96)
        $corner = ($x -lt 5 -or $x -ge 19) -and ($y -lt 5 -or $y -ge 8)
        $delta = 0
        for ($channel = $i; $channel -lt $i + 4; ++$channel) {
            $delta = [Math]::Max($delta, [Math]::Abs([int]$pixels[$channel] - [int]$expected[$channel]))
        }
        if ($delta -eq 0) { continue }
        if (!$corner -or $delta -gt 1) { throw "$Scenario pixel ($x,$y) differs by $delta" }
        ++$rounded
    }
    Write-Host "$Scenario compared 312 pixels, $rounded rounded edge differences"
}

# Keep the default comparison complete. An unavailable desktop compositor must
# not prevent running the independent shutdown, input, XAML and lifetime cases.
$functional = 'app','metadata','themes','automation','reconnect','keyboard','focus','resources','navigation','selection'
$rendering = 'hidden','visible','sequential','concurrent','pixels','states','implicit'
$scenarios = switch ($Group) {
    'Functional' { $functional }
    'Rendering' { $rendering }
    'All' { $functional + $rendering }
}
$reference = @{}
function Invoke-IslandClient([string] $Name, [string[]] $Arguments) {
    $native = 'runtimes/win10-x64/native/'
    $dir = "$Output\$Name"
    [void][IO.Directory]::CreateDirectory($dir)
    foreach ($file in $package.Files) {
        if (!$file.Path.StartsWith($native, [StringComparison]::OrdinalIgnoreCase)) { continue }
        $relative = $file.Path.Substring($native.Length)
        if ($relative -match '(^|[\\/])\.\.([\\/]|$)' -or [IO.Path]::IsPathRooted($relative)) {
            throw "Invalid layout path: $relative"
        }
        # The candidate may load the Windows App SDK platform libraries only.
        if ($Name -eq 'candidate' -and $relative -match '^Microsoft\.UI\.Xaml') { continue }
        $path = Join-Path $dir $relative
        [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($path))
        Copy-Item -LiteralPath "$Snapshot\layout\$($file.Path)" -Destination $path
        if ((Get-FileHash -LiteralPath $path).Hash -cne $file.Sha256) { throw "Hash mismatch for $relative" }
    }
    if ($Name -eq 'old') { Copy-Item "$dir\Microsoft.UI.Xaml.Controls.pri" "$dir\resources.pri" }
    Copy-Item "$Client\app\IslandApp.exe","$Client\app\Custom.xbf","$Client\app\Scene.xbf" $dir
    $folder = "$dir\Microsoft.UI.Xaml\Themes"
    [void][IO.Directory]::CreateDirectory($folder)
    foreach ($item in $hashes.Keys) {
        Copy-Item -LiteralPath "$themes\$item.xbf" -Destination $folder
        if ((Get-FileHash "$folder\$item.xbf").Hash -cne $hashes[$item]) { throw "Theme mismatch for $item" }
    }
    Copy-Item -LiteralPath "$folder\themeresources.xbf" -Destination $dir
    [void][IO.Directory]::CreateDirectory("$dir\System")
    foreach ($item in $systemHashes.Keys) {
        Copy-Item -LiteralPath "$system\$item.xbf" -Destination "$dir\System"
        if ((Get-FileHash "$dir\System\$item.xbf").Hash -cne $systemHashes[$item]) { throw "System mismatch for $item" }
    }
    Push-Location $dir
    try {
        $PSNativeCommandUseErrorActionPreference = $false
        foreach ($scenario in $scenarios) {
            $lines = @(& .\IslandApp.exe $scenario @Arguments)
            $status = $LASTEXITCODE
            $lines | Set-Content "$dir\$scenario.log"
            if ($status -ne 0) { throw "$Name/$scenario exited with $status. See $dir\$scenario.log" }
            if ($scenario -in 'metadata','resources','navigation','selection','states','implicit') {
                $lifetime = @($lines -cmatch '^metadata lifetime ')
                if ($lifetime.Count -ne 1) { throw "Missing metadata lifetime record for $Name" }
                Write-Host "$Name $lifetime"
                if ($Name -eq 'old' -and $lifetime[0] -ceq 'metadata lifetime SCLQ') {
                    Write-Warning 'The legacy metadata cache retained the application after dispatcher shutdown.'
                }
            }
            $results = @($lines -cmatch "^result $scenario ")
            if ($results.Count -ne 1) { throw "Missing result for $Name/$scenario" }
            if ($scenario -in 'states','implicit') {
                $samples = @($lines -cmatch '^raster ')
                if ($samples.Count -ne 1) { throw "Missing $Name/$scenario button pixel samples" }
                Compare-ButtonPixels $scenario $lines
                $samples[0]
            }
            if ($scenario -eq 'resources') {
                $expected = if ($package.Channel -eq 'Preview') { '00000000' } else { '80070057' }
                if ($results[0] -cnotlike "result resources 716 $expected 1 40 15 ?*") { throw "Unexpected compact resource result for $Name" }
                if ($lines -cnotcontains 'restored size 716') {
                    if ($Name -ne 'old') { throw 'Incorrect dictionary size after restoring theme' }
                    Write-Warning 'Legacy dictionary size reflects previously realized keys after a source change.'
                }
            }
            $results[0]
        }
    } finally { Pop-Location }
}

$old = @(Invoke-IslandClient 'old' @())
if (!$BaselineOnly) {
    $actual = @(Invoke-IslandClient 'candidate' @($Candidate))
    if (($old -join '|') -cne ($actual -join '|')) { throw "Island mismatch. Old [$old], candidate [$actual]" }
}
$old
"Passed $($package.Channel) x64. $Group scenarios: $($scenarios.Count). Baseline only: $BaselineOnly"
