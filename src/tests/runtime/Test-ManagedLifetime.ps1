# Copyright (c) Microsoft Corporation. All rights reserved.
# Licensed under the MIT License. See LICENSE in the project root for license information.

#Requires -Version 7.4
[CmdletBinding()]
param(
    [Parameter(Mandatory)] [string] $Candidate,
    [Parameter(Mandatory)] [string] $CsWinRTFeed,
    [string] $PackageCache = $env:NUGET_PACKAGES,
    [string] $WinUILibrary,
    [string] $InteractiveExperiencesLibrary
)

$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$Candidate = (Resolve-Path -LiteralPath $Candidate).Path
$CsWinRTFeed = (Resolve-Path -LiteralPath $CsWinRTFeed).Path
$package = "$CsWinRTFeed\Microsoft.Windows.CsWinRT.3.0.0-ci-actions.112.1.nupkg"
if ((Get-FileHash -LiteralPath $package).Hash -ne '9270B76BFCA48E339A08CF47F233704B53DEBB93E2FA6B33FB39CD4BDDE7CA86') {
    throw 'Unexpected C#/WinRT CI package'
}
if (!$PackageCache) { $PackageCache = "$HOME\.nuget\packages" }
if (!$WinUILibrary) { $WinUILibrary = "$PackageCache\microsoft.windowsappsdk.winui\1.8.260204000\lib\net6.0-windows10.0.17763.0\Microsoft.WinUI.dll" }
if (!$InteractiveExperiencesLibrary) {
    $InteractiveExperiencesLibrary = "$PackageCache\microsoft.windowsappsdk.interactiveexperiences\1.8.260125001\lib\net6.0-windows10.0.17763.0\Microsoft.InteractiveExperiences.Projection.dll"
}
$WinUILibrary = (Resolve-Path -LiteralPath $WinUILibrary).Path
$InteractiveExperiencesLibrary = (Resolve-Path -LiteralPath $InteractiveExperiencesLibrary).Path
$root = (Resolve-Path "$PSScriptRoot\..\..\..").Path
$managed = "$root\artifacts\managed"
$metadata = "$managed\metadata"
[void][IO.Directory]::CreateDirectory($metadata)
$inputs = Get-Content -LiteralPath "$Candidate\references.json" -Raw | ConvertFrom-Json
foreach ($file in $inputs) { Copy-Item -LiteralPath $file -Destination $metadata }
if (@(Get-ChildItem $metadata -Filter *.winmd).Count -ne $inputs.Count) { throw "Stale metadata in $metadata" }

# The CI feed is private to this verification run. Avoid installing a preview
# runtime into the existing SDK cache or changing the product's restore feeds.
[xml]$config = '<configuration><packageSources><clear/></packageSources></configuration>'
foreach ($source in @($CsWinRTFeed, $PackageCache, 'https://api.nuget.org/v3/index.json')) {
    $entry = $config.CreateElement('add')
    $entry.SetAttribute('key', "source$($config.configuration.packageSources.ChildNodes.Count)")
    $entry.SetAttribute('value', $source)
    [void]$config.configuration.packageSources.AppendChild($entry)
}
$config.Save("$managed\NuGet.config")

function Test-LifetimeClient([string] $Path, [string] $Name) {
    foreach ($mode in 'managed','native','derived') {
        foreach ($rootKind in 'managed','native') {
            $log = "$managed\$Name-$mode-$rootKind.txt"
            try { & $Path $mode $rootKind *> $log }
            catch { Get-Content $log | Out-Host; throw }
            "$Name, $mode construction, $rootKind root passed"
        }
    }
}

Push-Location "$PSScriptRoot\managed"
try {
    $common = @('-c','Release','--configfile',"$managed\NuGet.config",'-m:1',"-p:CandidateDir=$Candidate")
    $options = $common + @("-p:MetadataDir=$metadata","-p:RestorePackagesPath=$managed\packages")
    dotnet build LifetimeTests.csproj @options
    Test-LifetimeClient "$managed\bin\LifetimeTests\release\LifetimeTests.exe" 'JIT'
    dotnet publish LifetimeTests.csproj @options -p:PublishAot=true -p:IlcSingleThreaded=true -r win-x64 -o "$managed\aot"
    Test-LifetimeClient "$managed\aot\LifetimeTests.exe" 'AOT'
    dotnet build LegacyTests.csproj @common "-p:WinUILibrary=$WinUILibrary" "-p:InteractiveExperiencesLibrary=$InteractiveExperiencesLibrary"
    Test-LifetimeClient "$managed\bin\LegacyTests\release\LegacyTests.exe" 'Legacy'
} finally { Pop-Location }
