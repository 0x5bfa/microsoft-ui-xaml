# Copyright (c) Microsoft Corporation. All rights reserved.
# Licensed under the MIT License. See LICENSE in the project root for license information.
#requires -Version 7.2

$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/../../..").Path
$work = Join-Path "$root/artifacts/compat/tests" ([guid]::NewGuid().ToString('N'))
$tools = "$root/eng/scripts"
$kit = "${env:ProgramFiles(x86)}\Windows Kits\10"
$sdk = '10.0.26100.0'
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$vcVersion = (Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$cl = "$vs/VC/Tools/MSVC/$vcVersion/bin/Hostx64/x64/cl.exe"

function Assert-ProductError([scriptblock]$Action, [string]$Expected) {
    try { $null = & $Action } catch {
        if ($_.Exception.Message -notmatch $Expected) { throw }
        return
    }
    throw "Expected an error matching $Expected"
}

function New-ContractFixture([string]$Methods) {
    @"
namespace Microsoft.UI.Xaml.Controls {
    unsealed runtimeclass Button {
        Button();
        $Methods
        Int32 Value;
        static Int32 Identifier { get; };
    }
}
"@ | Set-Content ./fixture.idl
    & "$kit/bin/$sdk/x64/midlrt.exe" /nologo /winrt /nomidl /metadata_dir "$kit/UnionMetadata/$sdk" /reference "$kit/UnionMetadata/$sdk/Windows.winmd" /winmd ./Merged/Microsoft.UI.Xaml.winmd ./fixture.idl
    if ($LASTEXITCODE) { throw 'midlrt failed' }
}

dotnet build "$root/src/tools/WinUI.CodeGen/WinUI.CodeGen.csproj" -c Release --nologo -v:q
if ($LASTEXITCODE) { throw 'CodeGen build failed' }
[void](New-Item -ItemType Directory -Path "$work/layout/en-US","$work/Merged","$work/private/Merged" -Force)
$savedPath = $env:Path
$savedInclude = $env:Include
Push-Location $work
try {
    $env:Path = "$(Split-Path -Parent $cl);$env:Path"
    $env:Include = "$kit\Include\$sdk\winrt;$kit\Include\$sdk\um;$kit\Include\$sdk\shared;$savedInclude"
    New-ContractFixture 'void Open(); void Close();'
    Copy-Item ./Merged/Microsoft.UI.Xaml.winmd ./private/Merged
    'extern "C" int Named() { return 1; } extern "C" int OrdinalOnly() { return 2; }' | Set-Content fixture.cpp
    "EXPORTS`n Named @1`n OrdinalOnly @5 NONAME" | Set-Content fixture.def
    & $cl /nologo /LD fixture.cpp /link /NOENTRY /NODEFAULTLIB /DEF:fixture.def /OUT:layout/Microsoft.UI.Xaml.dll
    if ($LASTEXITCODE) { throw 'link failed' }
    'test' | Set-Content ./layout/en-US/Microsoft.UI.Xaml.dll.mui
    'test' | Set-Content ./layout/Microsoft.UI.Xaml.pri
    $entry = '<ActivatableClass ActivatableClassId="Microsoft.UI.Xaml.Controls.Button" ThreadingModel="both" />'
    $manifest = "<Data xmlns='urn:fixture'><Extension><InProcessServer><Path>Microsoft.UI.Xaml.dll</Path>$entry</InProcessServer></Extension></Data>"
    $manifest | Set-Content ./registrations.xml
    $settings = @{
        SourceRoot = $root
        Layout = "$work/layout"
        MergedWinMD = $work
        Registrations = "$work/registrations.xml"
        Channel = 'Preview'
    }

    & "$tools/New-XamlProductSnapshot.ps1" @settings -Output ./old
    & "$tools/New-XamlProductSnapshot.ps1" @settings -Output ./new
    & "$tools/Compare-XamlProduct.ps1" -Baseline ./old -Candidate ./new
    $exports = Get-Content old/exports.txt
    [void](New-Item -ItemType Directory -Path ./layout/runtimes-framework)
    Copy-Item ./layout/Microsoft.UI.Xaml.dll ./layout/runtimes-framework/
    & "$tools/New-XamlProductSnapshot.ps1" @settings -Output ./both
    if (@(Get-Content ./both/exports.txt | Where-Object { $_ -eq '#1 Named' }).Count -ne 2) {
        throw 'Expected both app-local and framework exports'
    }
    Remove-Item -LiteralPath ./layout/runtimes-framework/Microsoft.UI.Xaml.dll
    if ('#1 Named' -cnotin $exports -or '#5 NONAME' -cnotin $exports) { throw 'Missing PE export' }
    $lines = Get-Content old/public/Microsoft.UI.Xaml.winmd.txt
    foreach ($pattern in 'IButton type .*GuidAttribute=', 'IButton method Open slot=0 ', 'IButton method Close slot=1 ', 'Button type .*ComposableAttribute=', 'IButtonStatics method get_Identifier') {
        if (!($lines -match $pattern)) { throw "Missing metadata record: $pattern" }
    }

    New-ContractFixture 'void Close(); void Open();'
    & "$tools/New-XamlProductSnapshot.ps1" @settings -Output ./reordered
    Assert-ProductError { & "$tools/Compare-XamlProduct.ps1" ./old ./reordered } 'public/.+ changed'
    $manifest.Replace($entry, "$entry$entry") | Set-Content ./registrations.xml
    Assert-ProductError { & "$tools/New-XamlProductSnapshot.ps1" @settings -Output ./duplicate } 'Duplicate registration'
    'other' | Set-Content ./new/layout/Microsoft.UI.Xaml.pri
    Assert-ProductError { & "$tools/Compare-XamlProduct.ps1" ./old ./new } 'changed archive'
    'Product snapshot tests passed.'
} finally {
    $env:Path = $savedPath
    $env:Include = $savedInclude
    Pop-Location
}
