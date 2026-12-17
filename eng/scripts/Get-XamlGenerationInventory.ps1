# Copyright (c) Microsoft Corporation. All rights reserved.
# Licensed under the MIT License. See LICENSE in the project root for license information.

#requires -Version 7.4
<#
.SYNOPSIS
Lists legacy generation inputs and outputs for an x64 comparison build.
Reads checked-in destinations and the actual Controls generation manifests.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string] $SourceRoot,
    [Parameter(Mandatory)][ValidateSet('Preview','Final')][string] $Channel
)
$ErrorActionPreference = 'Stop'
$SourceRoot = (Resolve-Path -LiteralPath $SourceRoot).Path
$project = "$SourceRoot\dxaml\xcp\tools\XCPTypesAutoGen\RunCodeGen\xamlgen.runcodegen.proj"
[xml]$run = Get-Content -LiteralPath $project -Raw
$files = [Collections.Generic.Dictionary[string,object]]::new([StringComparer]::OrdinalIgnoreCase)
function Add-Output([string] $Path, [string] $Generator, [string] $Consumer, [string] $Replacement, [string] $Check) {
    $relative = [IO.Path]::GetRelativePath($SourceRoot, $Path).Replace('\','/')
    if ($relative.StartsWith('../') -or [IO.Path]::IsPathRooted($relative)) { throw "Unexpected output $Path" }
    if ($files.ContainsKey($relative)) {
        if ($files[$relative].Generator -ne $Generator) { throw "Conflicting generators for $relative" }
        return
    }
    $files.Add($relative, [pscustomobject][ordered]@{
        Channel = $Channel
        Generator = $Generator
        File = $relative
        Consumer = $Consumer
        Replacement = $Replacement
        Check = $Check
        Sha256 = (Get-FileHash -LiteralPath $Path).Hash
    })
}

function Add-ModelFile([string] $Path) {
    $target = switch -Regex ($Path) {
        'Stable|ETW' { 'XBF, events or diagnostics', 'WinUI.CodeGen tables', 'stable ID and mapping'; break }
        '\.idl$' { 'MIDL', 'authored IDL', 'WinMD contract'; break }
        '\\phone\\' { 'Phone', 'integrated controls and type metadata', 'registration and XBF'; break }
        '\\winrtgeneratedclasses\\|\\generated\\|Factories|Activators' {
            'Core or DXaml', 'C++/WinRT component and WinUI.CodeGen', 'activation and identity'; break
        }
        'SimpleProperties' { 'Core or XAML loader', 'runtime value storage', 'effective value'; break }
        'UIA' { 'Automation', 'projected enums', 'ABI and UIA'; break }
        default { 'Core or DXaml', 'runtime type metadata', 'WinMD and type lookup' }
    }
    Add-Output $Path XamlGen $target[0] $target[1] $target[2]
}

foreach ($item in $run.SelectNodes("//*[local-name()='FileInfo']")) {
    Add-ModelFile "$SourceRoot\dxaml\$($item.Destination)\$(Split-Path $item.Include -Leaf)"
}
foreach ($item in $run.SelectNodes("//*[local-name()='CreateItem' and starts-with(@AdditionalMetadata,'Destination=')]")) {
    $destination = $item.AdditionalMetadata.Substring('Destination='.Length)
    foreach ($file in Get-ChildItem -LiteralPath "$SourceRoot\dxaml\$destination" -Filter (Split-Path $item.Include -Leaf) -File) {
        Add-ModelFile $file.FullName
    }
}
# The sparse ETW table is a maintained input, outside RunCodeGen's copy list.
$etw = "$SourceRoot\eng\projection\indexes\StableEtwMethodIndexes.csv"
if (!(Test-Path -LiteralPath $etw)) { $etw = "$SourceRoot\dxaml\xcp\tools\XCPTypesAutoGen\XamlGen\StableEtwMethodIndexes.g.csv" }
Add-Output $etw 'source' 'ETW' 'WinUI.CodeGen tables' 'stable ID and mapping'
$projects = @('dll')
if ($Channel -eq 'Preview') { $projects += 'dll-tabular' }
foreach ($name in $projects) {
    $manifest = "$SourceRoot\BuildOutput\obj\amd64chk\src\controls\$name\DependencyPropertyCodeGen.outputs"
    foreach ($file in Get-Content -LiteralPath $manifest) {
        Add-Output $file "$name/DependencyPropertyCodeGen" $name 'WinUI.CodeGen' 'identifier, default and notification'
    }
    Add-Output "$SourceRoot\src\controls\$name\XamlMetadataProviderGenerated.h" "$name/T4" $name 'runtime type metadata' 'XBF lookup'
}
$files.Values | Sort-Object File -CaseSensitive -Culture en-US
