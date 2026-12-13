# Copyright (c) Microsoft Corporation. All rights reserved.
# Licensed under the MIT License. See LICENSE in the project root for license information.

#requires -Version 7.4
[CmdletBinding(DefaultParameterSetName='Compare')]
param(
    [Parameter(Mandatory)][string] $ProductRoot,
    [Parameter(Mandatory)][string] $Snapshot,
    [Parameter(Mandatory)][string] $Client,
    [Parameter(Mandatory,ParameterSetName='Compare')][string] $Candidate,
    [Parameter(Mandatory,ParameterSetName='Baseline')][switch] $BaselineOnly,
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
$interop = @(Get-ChildItem "$ProductRoot\packages\microsoft.frameworkudk\*\include\winrt\Microsoft.UI.Interop.h")
if ($interop.Count -ne 1) { throw 'Expected one FrameworkUdk projection' }
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$vc = "$vs\VC\Tools\MSVC\$(Get-Content "$vs\VC\Auxiliary\Build\Microsoft.VCToolsVersion.default.txt" -First 1)"
$kit = "${env:ProgramFiles(x86)}\Windows Kits\10"
$v = '10.0.26100.0'
$original = @{Path=$env:Path; Include=$env:Include; Lib=$env:Lib}
[void][IO.Directory]::CreateDirectory($Output)
Push-Location $Output
try {
    $env:Path = "$vc\bin\Hostx64\x64;$kit\bin\$v\x64;$env:Path"
    $env:Include = "$vc\include;$kit\Include\$v\ucrt;$kit\Include\$v\um;$kit\Include\$v\shared;$kit\Include\$v\winrt"
    $env:Lib = "$vc\lib\x64;$kit\Lib\$v\um\x64;$kit\Lib\$v\ucrt\x64"
    cl.exe /nologo /std:c++20 /EHsc /permissive- /Zc:__cplusplus /W3 /bigobj /Od /MD `
        "/I$Client\obj\projection" "/I$Client\obj\generated" "/I$Client\obj" "/I$($interop[0].Directory.Parent.FullName)" `
        "$PSScriptRoot\IslandApp\IslandApp.cpp" "$PSScriptRoot\IslandApp\Metadata.cpp" /link runtimeobject.lib windowsapp.lib ole32.lib user32.lib oleaut32.lib uiautomationcore.lib d3d11.lib
    mt.exe -nologo -manifest "$Client\obj\LegacyApp.manifest" "-outputresource:IslandApp.exe;#1"
} finally {
    Pop-Location
    foreach ($key in $original.Keys) { [Environment]::SetEnvironmentVariable($key, $original[$key]) }
}

$themes = "$ProductRoot\BuildOutput\obj\amd64chk\src\controls\dll\generated\Themes"
$files = @('themeresources','generic','themeresources_perf2026','generic_perf2026')
if ($package.Channel -eq 'Preview') { $files += 'compact_themeresources' }
$hashes = @{}
foreach ($name in $files) { $hashes[$name] = (Get-FileHash -LiteralPath "$themes\$name.xbf").Hash }

$system = "$ProductRoot\BuildOutput\obj\amd64chk\dxaml\xcp\dxaml\themes\autogen"
$systemHashes = @{}
foreach ($item in 'ThemeResources','Styles') {
    $systemHashes[$item] = (Get-FileHash -LiteralPath "$system\$item.xbf").Hash
}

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
    Copy-Item "$Output\IslandApp.exe","$Client\obj\generated\Custom.xbf","$Client\obj\generated\Scene.xbf" $dir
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
        foreach ($scenario in 'hidden','visible','sequential','concurrent','app','metadata','themes','pixels','automation','reconnect','keyboard','focus','resources','navigation','states','implicit') {
            $lines = @(& .\IslandApp.exe $scenario @Arguments)
            $status = $LASTEXITCODE
            $lines | Set-Content "$dir\$scenario.log"
            if ($scenario -in 'metadata','resources','navigation','states','implicit') {
                $lifetime = @($lines -cmatch '^metadata lifetime ')
                if ($lifetime.Count -ne 1) { throw "Missing metadata lifetime record for $Name" }
                Write-Host "$Name $lifetime"
                if ($Name -eq 'old' -and $lifetime[0] -ceq 'metadata lifetime SCLQ') {
                    Write-Warning 'The legacy metadata cache retained the application after dispatcher shutdown.'
                }
            }
            $results = @($lines -cmatch "^result $scenario ")
            if ($status -ne 0 -or $results.Count -ne 1) { throw "$Name/$scenario exited with $status. See $dir\$scenario.log" }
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
"Passed $($package.Channel) x64. Baseline only: $BaselineOnly"
