# Copyright (c) Microsoft Corporation. All rights reserved.
# Licensed under the MIT License. See LICENSE in the project root for license information.

#requires -Version 7.4
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string] $ProductRoot,
    [Parameter(Mandatory)][string] $CppWinRT,
    [Parameter(Mandatory)][string] $Output
)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$ProductRoot = (Resolve-Path -LiteralPath $ProductRoot).Path
$CppWinRT = (Resolve-Path -LiteralPath $CppWinRT).Path
$Output = [IO.Path]::GetFullPath($Output)
$tools = "$ProductRoot\BuildOutput\packaging\Debug\tools"
$metadata = "$ProductRoot\BuildOutput\obj\amd64chk\MergedWinMD\Merged"
$text = Get-Item "$ProductRoot\packages\microsoft.internal.winuidetails\*\lib\uap10.0\Microsoft.UI.Text.winmd"
$foundation = Get-Item "$ProductRoot\packages\microsoft.windowsappsdk.foundation\*\metadata"
if (@($text).Count -ne 1 -or @($foundation).Count -ne 1) { throw 'Expected a single version of WinUIDetails and Foundation.' }
$webview = "$ProductRoot\packages\Microsoft.Web.WebView2.1.0.3719.77\lib\Microsoft.Web.WebView2.Core.winmd"
$kit = "${env:ProgramFiles(x86)}\Windows Kits\10"
$version = '10.0.26100.0'
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$vc = "$vs\VC\Tools\MSVC\$(Get-Content "$vs\VC\Auxiliary\Build\Microsoft.VCToolsVersion.default.txt" -First 1)"
$environment = @{}
foreach ($name in 'Path','Include','Lib') { $environment[$name] = [Environment]::GetEnvironmentVariable($name) }

function New-ProjectItem([string] $Path) {
    @{ ItemSpec = $Path; FullPath = $Path; IsSystemReference = $Path.StartsWith($kit) }
}

[void](New-Item -ItemType Directory -Path "$Output\obj","$Output\app")
Push-Location "$Output\obj"
try {
    $env:Path = "$vc\bin\Hostx64\x64;$kit\bin\$version\x64;$env:Path"
    $env:Include = "$vc\include;$kit\Include\$version\ucrt;$kit\Include\$version\um;$kit\Include\$version\shared;$kit\Include\$version\winrt"
    $env:Lib = "$vc\lib\x64;$kit\Lib\$version\um\x64;$kit\Lib\$version\ucrt\x64"
    Copy-Item "$PSScriptRoot\LegacyApp\*" .
    '<Project />' | Set-Content LegacyApp.vcxproj
    $refs = @(
        "$metadata\Microsoft.UI.Xaml.winmd"
        "$metadata\Microsoft.UI.winmd"
        "$metadata\Microsoft.Foundation.winmd"
        "$metadata\Microsoft.Graphics.winmd"
        $text.FullName
        "$foundation\Microsoft.Windows.ApplicationModel.Resources.winmd"
        "$foundation\Microsoft.Windows.Storage.winmd"
        $webview
    )
    $options = $refs | ForEach-Object { '/reference'; $_ }
    midlrt.exe /nologo /winrt /nomidl /metadata_dir "$kit\UnionMetadata\$version" /reference "$kit\UnionMetadata\$version\Windows.winmd" @options /h LegacyApp.h /winmd LegacyApp.winmd View.idl
    & $CppWinRT -input sdk -input $refs -output projection -base
    & $CppWinRT -input LegacyApp.winmd -reference sdk -reference $refs -output generated -component -optimize -prefix -name LegacyApp

    $refs += Get-ChildItem "$kit\References\$version" -File -Recurse -Filter '*.winmd' | ForEach-Object FullName
    $settings = @{
        ProjectPath = "$pwd\LegacyApp.vcxproj"
        ProjectName = 'LegacyApp'
        RootNamespace = 'LegacyApp'
        Language = 'CppWinRT'
        LanguageSourceExtension = '.cpp'
        OutputPath = "$pwd\generated\"
        OutputType = 'winmdobj'
        BuildConfiguration = 'Release'
        XamlPlatform = 'UWP'
        ReferenceAssemblyPaths = @(New-ProjectItem "$env:windir\Microsoft.NET\Framework64\v4.0.30319"; New-ProjectItem $metadata)
        ReferenceAssemblies = @($refs | ForEach-Object { New-ProjectItem $_ })
        XamlApplications = @()
        XamlPages = @(
            New-ProjectItem "$pwd\View.xaml"
            New-ProjectItem "$pwd\Custom.xaml"
            New-ProjectItem "$pwd\Scene.xaml"
        )
        TargetPlatformMinVersion = '10.0.19041.0'
        IsPass1 = $true
        WindowsSdkPath = "$kit\"
        SavedStateFile = "$pwd\generated\save.xml"
        GenXbfPath = "$tools\"
        PrecompiledHeaderFile = 'pch.h'
        XAMLFingerprint = $false
        UseVCMetaManaged = $false
        LocalAssembly = $null
        FeatureControlFlags = ''
        CodeGenerationControlFlags = ''
        ClIncludeFiles = @(New-ProjectItem "$pwd\View.h")
        CIncludeDirectories = "$pwd"
        TargetFileName = 'LegacyApp.dll'
    }
    foreach ($pass in 1,2) {
        if ($pass -eq 2) {
            $settings.IsPass1 = $false
            $settings.LocalAssembly = @(New-ProjectItem "$pwd\LegacyApp.winmd")
        }
        $settings | ConvertTo-Json -Depth 5 | Set-Content "in$pass.json" -Encoding utf8NoBOM
        try { & "$tools\net472\XamlCompiler.exe" "$pwd\in$pass.json" "$pwd\out$pass.json" }
        catch {
            if (Test-Path "out$pass.json") {
                (Get-Content "out$pass.json" -Raw | ConvertFrom-Json).MSBuildLogEntries |
                    Where-Object Type -ne 0 | ForEach-Object Message | Out-Host
            }
            throw
        }
    }
    # Exercise the unpackaged, self-contained runtime without registering any
    # classes globally. Use the private manifest for DispatcherQueue and IXP.
    $native = "$ProductRoot\BuildOutput\packaging\Debug\runtimes\win10-x64\native"
    [xml]$registrations = Get-Content "$ProductRoot\BuildOutput\obj\amd64chk\MergedWinMD\private\LiftedWinRTClassRegistrations.xml" -Raw
    $manifest = [xml]'<assembly manifestVersion="1.0" xmlns="urn:schemas-microsoft-com:asm.v1" />'
    foreach ($server in $registrations.SelectNodes("//*[local-name()='InProcessServer']")) {
        if (!(Test-Path -LiteralPath "$native\$($server.Path)" -PathType Leaf)) { continue }
        $file = $manifest.CreateElement('file', $manifest.DocumentElement.NamespaceURI)
        $file.SetAttribute('name', $server.Path)
        foreach ($type in $server.ActivatableClass) {
            $entry = $manifest.CreateElement('activatableClass', 'urn:schemas-microsoft-com:winrt.v1')
            $entry.SetAttribute('name', $type.ActivatableClassId)
            $entry.SetAttribute('threadingModel', $type.ThreadingModel)
            [void]$file.AppendChild($entry)
        }
        [void]$manifest.DocumentElement.AppendChild($file)
    }
    $manifest.Save("$pwd\LegacyApp.manifest")
    cl.exe /nologo /std:c++20 /EHsc /permissive- /Zc:__cplusplus /W3 /bigobj /Igenerated /Iprojection /I. /O1 /MD LegacyApp.cpp /link runtimeobject.lib windowsapp.lib ole32.lib user32.lib
    mt.exe -nologo -manifest LegacyApp.manifest "-outputresource:LegacyApp.exe;#1"
    Copy-Item LegacyApp.exe,generated\View.xbf ..\app
    Get-ChildItem ..\app -File | ForEach-Object {
        [ordered]@{ Name = $_.Name; Sha256 = (Get-FileHash -LiteralPath $_.FullName).Hash }
    } | ConvertTo-Json | Set-Content ..\client.json
} finally {
    Pop-Location
    foreach ($name in $environment.Keys) { [Environment]::SetEnvironmentVariable($name, $environment[$name]) }
}
