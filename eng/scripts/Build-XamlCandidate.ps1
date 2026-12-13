# Copyright (c) Microsoft Corporation. All rights reserved.
# Licensed under the MIT License. See LICENSE in the project root for license information.

#Requires -Version 7.4
[CmdletBinding()]
param(
    [Parameter(Mandatory)] [string] $ProductRoot,
    [Parameter(Mandatory)] [string] $CppWinRT,
    [ValidateSet('amd64chk', 'amd64fre')] [string] $Configuration = 'amd64chk',
    [string] $Output,
    [switch] $GenerateOnly
)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$root = (Resolve-Path "$PSScriptRoot\..\..").Path
$ProductRoot = (Resolve-Path -LiteralPath $ProductRoot).Path
$CppWinRT = (Resolve-Path -LiteralPath $CppWinRT).Path
if ((Get-FileHash -LiteralPath $CppWinRT).Hash -ne '5779330B2E07D4A2C77BDB7AE39022FE76B561400CBCCE95FE0E16194BB178BA') {
    throw 'Use bin\cppwinrt.exe from Microsoft.Windows.CppWinRT 3.1.261203.4.'
}
$target = "$ProductRoot\BuildOutput\obj\$Configuration"
$idlRoot = 'dxaml\xcp\dxaml\idl\winrt'
$packages = "$ProductRoot\packages"
$merged = "$target\$idlRoot\merged\Merged"
$controls = "$target\controls\idl\Unmerged\Microsoft.UI.Xaml.Controls.g.winmd"
$src = "$root\src"
$author = "$src\tools\WinUI.CodeGen"
$tool = "$root\artifacts\winui\x64\Release\bin\WinUI.CodeGen\WinUI.CodeGen.dll"
if (!$Output) { $Output = "$root\artifacts\candidate\$Configuration" }
$Output = [IO.Path]::GetFullPath($Output)
[void][IO.Directory]::CreateDirectory($Output)

function Get-ProductDependency([string] $Pattern) {
    $paths = @(Get-Item -Path "$packages\$Pattern" -ErrorAction SilentlyContinue)
    if ($paths.Count -ne 1) { throw "Expected one restored dependency for $Pattern in $packages" }
    $paths[0].FullName
}

function Write-AuthoringMetadata([string] $Group, [string] $Name) {
    # Only reuse preprocessor definitions and include paths. Never execute a
    # command from the build log or write into the comparison product.
    $dir = "$target\$idlRoot\$Group"
    $source = "$root\$idlRoot\$Group\$Name.idl"
    $log = Get-ChildItem "$dir\*.tlog" -Filter 'midl.command*' -Recurse | Select-Object -First 1
    if (!$log) { throw "Build the product IDL project first: $dir" }
    $lines = Get-Content -LiteralPath $log.FullName -Encoding Unicode
    $match = @($lines | Select-String -SimpleMatch "\$Name.idl" | Where-Object { $_.Line.StartsWith('^') })
    if ($match.Count -ne 1) { throw "No unique command for $Name in $log" }
    $prefix = ($lines[$match[0].LineNumber] -split ' /winrt ', 2)[0]
    $flags = foreach ($token in [regex]::Matches($prefix, '(?:[^\s"]|"[^"]*")+')) { $token.Value.Replace('"', '') }
    for ($i = 0; $i -lt $flags.Count; ++$i) {
        if ($flags[$i] -eq '/D') {
            if ($flags[++$i] -notmatch '^\w+(=[\w.]+)?$') { throw "Invalid MIDL definition for $Name" }
        } elseif ($flags[$i] -notmatch '^/I.+') { throw "Unexpected MIDL option $($flags[$i])" }
    }

    $mid = "$Output\idl\$Group"
    [void][IO.Directory]::CreateDirectory($mid)
    Push-Location $mid
    try {
        foreach ($mode in 'public','internal') {
            $options = @($flags) + @("/I$author")
            if ($mode -eq 'internal') {
                $define = if ($Group -eq 'core') { 'MUX_BUILD_CORE_METADATA=1' } else { 'MUX_BUILD_METADATA=1' }
                $options += @('/D',$define)
            }
            $options += @('/winrt','/W1','/nologo','/char','unsigned','/env','x64','/lcid','1033',
                '/h',"$mode.h",'/target','NT100','/metadata_dir',$contracts,'/nomidl','/no_stamp',
                '/no_settings_comment','/sal','/Zp8','/ms_ext','/enable_true_async','true','/ns_prefix',
                'optional','/winmd',"$mode.winmd",'/winrt_header',"$mode.winrt.h",'/noattributename',$source)
            try { midlrt.exe @options *> "$mode.log" }
            catch { Get-Content "$mode.log" -Tail 10 | Out-Host; throw }
        }
        dotnet $tool contract "$dir\$Name.winmd" original.txt | Out-Host
        dotnet $tool contract public.winmd public.txt | Out-Host
        if ((Get-FileHash public.txt).Hash -ne (Get-FileHash original.txt).Hash) {
            throw "Public metadata drift in $Name. Compare original.txt and public.txt in $mid."
        }
        @{ Contract = "$mid\public.winmd"; Authoring = "$mid\internal.winmd"; Preview = $flags -contains 'MUX_PRERELEASE' }
    } finally { Pop-Location }
}

$environment = @{}
foreach ($name in 'Path','Include','Lib') { $environment[$name] = [Environment]::GetEnvironmentVariable($name) }
Push-Location $root
try {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    $vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    $vc = "$vs\VC\Tools\MSVC\$(Get-Content "$vs\VC\Auxiliary\Build\Microsoft.VCToolsVersion.default.txt" -First 1)"
    $sdk = "${env:ProgramFiles(x86)}\Windows Kits\10"
    $v = '10.0.26100.0'
    $env:Path = "$vc\bin\Hostx64\x64;$sdk\bin\$v\x64;$env:Path"
    $env:Include = "$vc\include;$sdk\Include\$v\ucrt;$sdk\Include\$v\um;$sdk\Include\$v\shared;$sdk\Include\$v\winrt"
    $env:Lib = "$vc\lib\x64;$sdk\Lib\$v\um\x64;$sdk\Lib\$v\ucrt\x64"

    dotnet build "$author\WinUI.CodeGen.csproj" -c Release --nologo
    $contracts = Get-ProductDependency 'Microsoft.Windows.SDK.Contracts.*\ref\netstandard2.0'
    $pairs = @(
        Write-AuthoringMetadata 'controls' 'microsoft.ui.xaml.controls.controls'
        Write-AuthoringMetadata 'core' 'microsoft.ui.xaml.coretypes'
    )
    $refs = @(
        "$merged\Microsoft.UI.winmd"
        "$merged\Microsoft.Foundation.winmd"
        "$merged\Microsoft.Graphics.winmd"
        Get-ProductDependency 'microsoft.internal.winuidetails\*\lib\uap10.0\Microsoft.UI.Text.winmd'
        Get-ProductDependency 'microsoft.windowsappsdk.foundation\*\metadata\Microsoft.Windows.ApplicationModel.Resources.winmd'
        Get-ProductDependency 'microsoft.windowsappsdk.foundation\*\metadata\Microsoft.Windows.Storage.winmd'
        Get-ProductDependency 'Microsoft.Web.WebView2.*\lib\Microsoft.Web.WebView2.Core.winmd'
    )
    $inputs = @("$merged\Microsoft.UI.Xaml.winmd", $controls)
    ConvertTo-Json -InputObject ($inputs + $refs) | Set-Content "$Output\references.json" -Encoding utf8NoBOM
    $prefix = 'Microsoft.UI.Xaml'
    $selection = Get-Content "$src\tests\runtime\Candidate.json" -Raw | ConvertFrom-Json -AsHashtable
    $components = foreach ($name in $selection.Keys) {
        $leaf = $name.Split('.')[-1]
        $folder = if ($name.StartsWith('Controls.')) { 'controls' } else { 'runtime' }
        @{
            Name = "$prefix.$name"
            Header = "$folder/$leaf/$leaf.mux.h"
            Handwritten = $selection[$name] -eq '*'
            Implemented = @($selection[$name].Split(' ', [StringSplitOptions]::RemoveEmptyEntries))
        }
    }
    $includes = $components.Name
    & $CppWinRT -input $inputs -reference sdk -reference $refs -include $includes -name $prefix -prefix -component "$Output\stubs" -output "$Output\gen" -optimize -base
    & $CppWinRT -input sdk -input $refs -reference $inputs -output "$Output\deps" -base
    @{
        Prefix = $prefix
        Components = $components
        Pairs = $pairs
        Metadata = $inputs
        Templates = "$Output\stubs"
        Tables = "$root\dxaml\xcp\tools\XCPTypesAutoGen\XamlGen"
        Output = "$Output\mux"
        AllowIncompleteSurface = $true
    } | ConvertTo-Json -Depth 6 | Set-Content "$Output\config.json" -Encoding utf8NoBOM
    dotnet $tool generate "$Output\config.json"
    if ($GenerateOnly) { return }

    $cc = @('/nologo','/c','/std:c++20','/EHsc','/permissive-','/Zc:__cplusplus','/bigobj','/MD','/W3','/Od',
        "/I$Output\gen","/I$Output\deps","/I$Output\mux","/I$src","/I$src\runtime\WinRT",
        "/I$(Get-ProductDependency 'microsoft.frameworkudk\*\include')")
    if (@($pairs.Preview | Select-Object -Unique).Count -ne 1) { throw 'Inconsistent product channels in IDL inputs' }
    if ($pairs[0].Preview) { $cc += '/DMUX_PRERELEASE' }
    $pch = "/Fp$Output\Runtime.pch"
    $objects = @()
    # Compile each selected component's optional translation unit with the
    # same inputs as its generated header.
    $implementations = foreach ($component in $components) {
        $unit = [IO.Path]::ChangeExtension($component.Header, 'cpp')
        if (Test-Path -LiteralPath "$src\$unit" -PathType Leaf) {
            $unit.Substring(0, $unit.Length - 4)
        }
    }
    $sources = @('runtime\lifetime\Lifetime','runtime\DependencyProperty\Property',
        'runtime\WinRT\Component',
        'runtime\FrameworkElement\Values',
        'runtime\UIElement\Layout',
        'controls\Grid\LayoutControls',
        'runtime\WinRT\Host',
        'runtime\WinRT\DrawingDevice',
        'runtime\WinRT\Island',
        'runtime\UIElement\Visual',
        'runtime\RenderTargetBitmap\Bitmap',
        'runtime\UIElement\Input',
        'runtime\UIElement\PointerInput',
        'controls\Control\Interaction',
        'runtime\VisualStateManager\VisualStates',
        'runtime\Application\Xbf',
        'runtime\Application\Startup',
        'runtime\AutomationPeer\Automation',
        'runtime\AutomationPeer\Provider',
        'tests\runtime\CandidateTests',
        'tests\runtime\IntegrationTests') + @($implementations)
    foreach ($file in $sources) {
        $name = Split-Path $file -Leaf
        $object = "$Output\$name.obj"
        $mode = if ($objects.Count) { '/YuRuntime.h' } else { '/YcRuntime.h' }
        cl.exe @cc $pch $mode "/Fo$object" "$src\$file.cpp"
        if (!$file.StartsWith('tests\')) { $objects += $object }
    }
    $libs = @('windowsapp.lib','ole32.lib','runtimeobject.lib','user32.lib','gdi32.lib','oleaut32.lib','comctl32.lib','uiautomationcore.lib','d2d1.lib','d3d11.lib')
    link.exe /nologo /dll "/out:$Output\WinUI.Candidate.dll" @objects @libs
    link.exe /nologo "/out:$Output\CandidateTests.exe" "$Output\CandidateTests.obj" @objects @libs
    & "$Output\CandidateTests.exe"
    link.exe /nologo "/out:$Output\IntegrationTests.exe" "$Output\IntegrationTests.obj" @objects @libs
    & "$Output\IntegrationTests.exe"
    cl.exe @cc $pch /YuRuntime.h "/Fo$Output\TestHost.obj" "$src\tests\runtime\TestHost.cpp"
    link.exe /nologo /dll "/out:$Output\WinUI.TestHost.dll" "$Output\TestHost.obj" @objects @libs
} finally {
    Pop-Location
    foreach ($key in $environment.Keys) { [Environment]::SetEnvironmentVariable($key, $environment[$key]) }
}
