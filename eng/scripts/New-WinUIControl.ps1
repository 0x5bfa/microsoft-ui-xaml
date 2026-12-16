# Copyright (c) Microsoft Corporation. All rights reserved.
# Licensed under the MIT License. See LICENSE in the project root for license information.

[CmdletBinding(SupportsShouldProcess)]
param(
    [Parameter(Mandatory, Position = 0)]
    [ValidatePattern('^[A-Z][A-Za-z0-9]*$')]
    [string]$Name
)

$ErrorActionPreference = 'Stop'
$root = Join-Path $PSScriptRoot '../..' -Resolve
$runtime = Join-Path $root 'src/runtime'
$controlPath = "Microsoft.UI.Xaml.Controls\$Name"
$controlDir = Join-Path $runtime $controlPath
$component = Join-Path $root "src/projection/components/$Name.json"
$contracts = Join-Path $root 'eng/build/Controls.props'
$resources = Join-Path $root 'src/resources/ResourceInputs.props'
$encoding = [Text.UTF8Encoding]::new($false)
$crlf = [string][char]13 + [char]10

if ($Name -match '^(CON|PRN|AUX|NUL|COM[0-9]|LPT[0-9])$') {
    throw "'$Name' is a reserved Windows file name."
}
$declaration = '\bruntimeclass\s+' + [regex]::Escape($Name) + '\b'
$existing = Get-ChildItem -LiteralPath $runtime -Recurse -Filter '*.idl' -File |
    Select-String -Pattern $declaration -List | Select-Object -First 1
if ($existing -or (Test-Path -LiteralPath $controlDir) -or (Test-Path -LiteralPath $component)) {
    throw "'$Name' already has a runtime declaration, directory or component registration."
}

function Add-ProjectItems([string]$Text, [string]$Items) {
    $close = [regex]::Match($Text, '(?m)^</Project>\s*\z')
    if (!$close.Success) { throw 'Cannot find the MSBuild project closing tag.' }
    $newLine = if ($Text.Contains($crlf)) { $crlf } else { [string][char]10 }
    return $Text.Insert($close.Index, ($Items.TrimEnd() -replace '\r?\n', $newLine) + $newLine)
}

$contractItems = @'
  <ItemGroup>
    <ControlIdl Include="$(WinUIRepository)src\runtime\{0}\{1}.idl" />
  </ItemGroup>
'@ -f $controlPath, $Name
$resourceItems = @'
  <ItemGroup>
    <_WinUIThemeSource Include="$(_WinUIRuntimeRoot){0}\{1}.xaml" Group="Controls" Kind="DefaultStyle" />
    <_WinUIThemeSource Include="$(_WinUIRuntimeRoot){0}\{1}.xaml" Group="Controls" Kind="StylePerf2026" />
    <_WinUIThemeSource Include="$(_WinUIRuntimeRoot){0}\{1}_themeresources.xaml" Group="Controls" Kind="ThemeResources" />
    <_WinUIThemeSource Include="$(_WinUIRuntimeRoot){0}\{1}_themeresources.xaml" Group="Controls" Kind="ThemeResourcesPerf2026" />
  </ItemGroup>
'@ -f $controlPath, $Name
$originalContracts = [IO.File]::ReadAllBytes($contracts)
$originalResources = [IO.File]::ReadAllBytes($resources)
$updatedContracts = Add-ProjectItems ([IO.File]::ReadAllText($contracts)) $contractItems
$updatedResources = Add-ProjectItems ([IO.File]::ReadAllText($resources)) $resourceItems
$files = [ordered]@{}
$files[$component] = @'
{
  "Controls.NEWCONTROL": ""
}
'@
$files[(Join-Path $controlDir "$Name.idl")] = @'
namespace MU_XC_NAMESPACE
{
    [MUX_PREVIEW]
    [webhosthidden]
    unsealed runtimeclass NEWCONTROL : Microsoft.UI.Xaml.Controls.Control
    {
        NEWCONTROL();
        Object Placeholder{ get; set; };
        static Microsoft.UI.Xaml.DependencyProperty PlaceholderProperty{ get; };
    }
}
'@
$files[(Join-Path $controlDir "$Name.h")] = @'
// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.NEWCONTROL.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct NEWCONTROL : generated::NEWCONTROLT<NEWCONTROL>
    {
        NEWCONTROL();
    };
}
'@
$files[(Join-Path $controlDir "$Name.cpp")] = @'
// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "runtime/Microsoft.UI.Xaml.Controls/NEWCONTROL/NEWCONTROL.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    NEWCONTROL::NEWCONTROL()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::NEWCONTROL>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
    }
}
'@
$files[(Join-Path $controlDir "$Name.xaml")] = @'
<!-- Copyright (c) Microsoft Corporation. Licensed under the MIT License. -->
<ResourceDictionary xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation"
                    xmlns:controls="using:Microsoft.UI.Xaml.Controls">
  <Style TargetType="controls:NEWCONTROL">
    <Setter Property="Template">
      <Setter.Value>
        <ControlTemplate TargetType="controls:NEWCONTROL">
          <TextBlock Text="I am a NEWCONTROL" />
        </ControlTemplate>
      </Setter.Value>
    </Setter>
  </Style>
</ResourceDictionary>
'@
$files[(Join-Path $controlDir ("{0}_themeresources.xaml" -f $Name))] = @'
<!-- Copyright (c) Microsoft Corporation. Licensed under the MIT License. -->
<ResourceDictionary xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation" />
'@

if (!$PSCmdlet.ShouldProcess($controlDir, "Create and register $Name")) { return }

$created = [Collections.Generic.List[string]]::new()
$madeDirectory = $false
$writingRegistrations = $false
try {
    New-Item -Path $controlDir -ItemType Directory | Out-Null
    $madeDirectory = $true
    foreach ($path in $files.Keys) {
        $content = $files[$path].Replace('NEWCONTROL', $Name) -replace '\r?\n', $crlf
        $stream = [IO.File]::Open($path, [IO.FileMode]::CreateNew)
        try {
            $created.Add($path)
            $bytes = $encoding.GetBytes($content + $crlf)
            $stream.Write($bytes, 0, $bytes.Length)
        } finally {
            $stream.Dispose()
        }
    }
    $writingRegistrations = $true
    [IO.File]::WriteAllText($contracts, $updatedContracts, $encoding)
    [IO.File]::WriteAllText($resources, $updatedResources, $encoding)
} catch {
    if ($writingRegistrations) {
        [IO.File]::WriteAllBytes($contracts, $originalContracts)
        [IO.File]::WriteAllBytes($resources, $originalResources)
    }
    foreach ($path in $created) { Remove-Item -LiteralPath $path }
    if ($madeDirectory) { [IO.Directory]::Delete($controlDir) }
    throw
}

Get-Item -LiteralPath $controlDir
