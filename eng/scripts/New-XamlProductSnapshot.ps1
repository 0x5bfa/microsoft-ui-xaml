# Copyright (c) Microsoft Corporation. All rights reserved.
# Licensed under the MIT License. See LICENSE in the project root for license information.
#requires -Version 7.2
<#
.SYNOPSIS
Archives one freshly built WinUI package layout and its ABI inputs. Use a
different directory per configuration. Run outside the product SDK environment.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$SourceRoot,
    [Parameter(Mandatory)][string]$Layout,
    [Parameter(Mandatory)][string]$MergedWinMD,
    [Parameter(Mandatory)][string]$Registrations,
    [Parameter(Mandatory)][string]$Output,
    [Parameter(Mandatory)][ValidateSet('Preview','Final')][string]$Channel,
    [string]$Package,
    [string]$CodeGen = "$PSScriptRoot/../../artifacts/winui/x64/Release/bin/WinUI.CodeGen/WinUI.CodeGen.dll"
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$revision = git -C $SourceRoot rev-parse HEAD
if ($LASTEXITCODE) { throw 'SourceRoot must be a Git checkout' }
$layoutPath = (Resolve-Path -LiteralPath $Layout).Path
$dest = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
if ((Test-Path -LiteralPath $dest) -or [IO.Path]::GetRelativePath($layoutPath, $dest) -notmatch '^(\.\.[\\/]|[a-zA-Z]:)') {
    throw "Use a new output directory outside $layoutPath"
}

function Write-XamlMetadata([string]$Mode, [string]$InputFile, [string]$OutputFile) {
    dotnet $CodeGen $Mode $InputFile $OutputFile
    if ($LASTEXITCODE) { throw "Cannot read $Mode from $InputFile" }
}

[xml]$xml = Get-Content -LiteralPath $Registrations -Raw
$classes = [Collections.Generic.Dictionary[string,string]]::new([StringComparer]::Ordinal)
foreach ($server in $xml.SelectNodes("//*[local-name()='InProcessServer']")) {
    $path = $server.SelectSingleNode("*[local-name()='Path']").InnerText
    foreach ($activatable in $server.SelectNodes("*[local-name()='ActivatableClass']")) {
        $id = $activatable.GetAttribute('ActivatableClassId')
        $threading = $activatable.GetAttribute('ThreadingModel')
        if (!$id -or !$threading -or !$path) { throw "Incomplete registration for $id in $Registrations" }
        if (!$classes.TryAdd($id, "$path $threading")) { throw "Duplicate registration for $id in $Registrations" }
    }
}
if (!$classes.ContainsKey('Microsoft.UI.Xaml.Controls.Button')) { throw 'Missing Button registration' }

# Archive a complete deployment, keeping the private metadata out of the payload.
$files = @(Get-ChildItem -LiteralPath $layoutPath -Recurse -File)
$core = @($files | Where-Object Name -eq 'Microsoft.UI.Xaml.dll')
if (!$core.Count) { throw "Missing Microsoft.UI.Xaml.dll in $layoutPath" }
$tabular = 'Microsoft.UI.Xaml.Controls.Tabular.dll'
if ($Channel -eq 'Final' -and ($tabular -in $files.Name -or $classes.Values -like "$tabular *")) {
    throw 'Preview-only Tabular DLL or registration found in final layout'
}

[void][IO.Directory]::CreateDirectory($dest)
# Keep build repairs separate from the revision identifier. A worktree built
# from a locally repaired baseline must remain reproducible from the archive.
git -C $SourceRoot diff --binary --no-ext-diff "--output=$dest/source.patch" HEAD --
if ($LASTEXITCODE) { throw 'Could not record source changes' }
$classes.Keys | Sort-Object -CaseSensitive -Culture en-US | ForEach-Object {
    "$_ $($classes[$_])"
} | Set-Content -LiteralPath "$dest/registrations.txt" -Encoding utf8NoBOM
Copy-Item -LiteralPath $Registrations -Destination "$dest/registrations.xml"
if ($Package) {
    $nupkg = Get-Item -LiteralPath $Package
    if ($nupkg.Extension -ne '.nupkg') { throw "Expected a WinUI package: $Package" }
    Copy-Item -LiteralPath $nupkg.FullName -Destination "$dest/$($nupkg.Name)"
    Copy-Item -LiteralPath "$MergedWinMD/private/LiftedWinRTClassRegistrations.xml" -Destination "$dest/test-registrations.xml"
    & "$PSScriptRoot/Test-XamlSource.ps1" -Root $SourceRoot -Capture "$dest/source.json"
    & "$PSScriptRoot/Get-XamlGenerationInventory.ps1" -SourceRoot $SourceRoot -Channel $Channel |
        Export-Csv -LiteralPath "$dest/generation.csv" -Encoding utf8NoBOM
}
foreach ($flavor in 'public','private') {
    $dir = if ($flavor -eq 'public') { "$MergedWinMD/Merged" } else { "$MergedWinMD/private/Merged" }
    if (!(Test-Path -LiteralPath "$dir/Microsoft.UI.Xaml.winmd" -PathType Leaf)) { throw "Missing $flavor XAML WinMD in $dir" }
    [void][IO.Directory]::CreateDirectory("$dest/$flavor")
    foreach ($wm in Get-ChildItem -LiteralPath $dir -File -Filter '*.winmd') {
        $copy = "$dest/$flavor/$($wm.Name)"
        Copy-Item -LiteralPath $wm.FullName -Destination $copy
        Write-XamlMetadata contract $copy "$copy.txt"
    }
}

$exports = [Collections.Generic.List[string]]::new()
$machine = $null
$layoutFiles = foreach ($file in $files | Sort-Object FullName -CaseSensitive -Culture en-US) {
    $relative = [IO.Path]::GetRelativePath($layoutPath, $file.FullName).Replace('\','/')
    $copy = "$dest/layout/$relative"
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($copy))
    Copy-Item -LiteralPath $file.FullName -Destination $copy
    if ($file.Name -match '^Microsoft\.UI\.Xaml(\.Controls(\.Tabular|\.Charts)?|\.Phone)?\.dll$') {
        # A package can include both the app-local and framework payloads.
        Write-XamlMetadata exports $copy "$dest/exports.tmp"
        $lines = [IO.File]::ReadAllLines("$dest/exports.tmp")
        $arch = $lines[0] -replace '^Machine ', ''
        if ($machine -and $machine -cne $arch) { throw "Mixed architectures in package at $relative" }
        $machine = $arch
        $exports.Add("File $relative")
        $exports.AddRange($lines)
    }
    [pscustomobject]@{ Path = $relative; Sha256 = (Get-FileHash -LiteralPath $copy).Hash }
}
Remove-Item -LiteralPath "$dest/exports.tmp"
[IO.File]::WriteAllLines("$dest/exports.txt", $exports)
[ordered]@{
    Schema = 2
    Revision = $revision
    Inputs = @(Get-ChildItem -LiteralPath $dest -Recurse -File | Where-Object {
        [IO.Path]::GetRelativePath($dest, $_.FullName) -notmatch '^layout[\\/]'
    } | Sort-Object FullName | ForEach-Object {
        [ordered]@{ Path = [IO.Path]::GetRelativePath($dest, $_.FullName).Replace('\','/'); Sha256 = (Get-FileHash -LiteralPath $_.FullName).Hash }
    })
    Channel = $Channel
    Machine = $machine
    Classes = $classes.Count
    Files = @($layoutFiles | Sort-Object Path -CaseSensitive)
} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath "$dest/product.json" -Encoding utf8NoBOM
"Saved $Channel $machine $revision ($($classes.Count) registrations, $($files.Count) package files)"
