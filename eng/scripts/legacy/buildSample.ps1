# Copyright (c) Microsoft Corporation. All rights reserved.
# Licensed under the MIT License. See LICENSE in the project root for license information.

<#
.SYNOPSIS

This scripts builds a sample app, such as WinUIGallery, using either 
local build output, or a WinUI component package or published WindowsAppSDK package.

.DESCRIPTION 

Use the -experimental flag if building for an Experimental branch
(sets the finalRelease build flag to false)

For example:

buildSample WinUIGallery 1.1.1
buildSample WinUIGallery 1.1.1 -unpackaged -experimental -selfcontained -dbg

#> 


param(
    [Parameter(Mandatory=$true)] $sampleName,
    [Parameter(Mandatory=$true)] $windowsAppSdkVersion = $null,
    [switch] $dbg = $false,
    [switch] $unpackaged = $false,
    [switch] $selfcontained = $false,
    [switch] $experimental = $false)


if($env:repoRoot -eq $null)
{
    write-error "Must be in an init'd repo"
    exit
}

$arch = $env:BUILDPLATFORM

$configuration = if($dbg) { "Debug" } else { "Release" }

nuget install Microsoft.WindowsAppSDK -Version $windowsAppSdkVersion

# Build the solution with the `WindowsAppSdkPackageVersion` property set.
# The reason for having to specify multiple package versions is due to how vcxproj handles nuget packages
# (you must explictly refer to each package; vcxproj does not pull in package dependencies automatically).
if($experimental ) 
{
    $muxFinalRelease = "/p:MUXFinalRelease=false"
} 
else 
{
    $muxFinalRelease = "/p:MUXFinalRelease=true"
}

if($selfcontained)
{
    $containedFlag = "/p:WindowsAppSDKSelfContained=true"
}

if($unpackaged)
{
    $packageType = "/p:WindowsPackageType=None"
}
else
{
    $packageType = "/p:WindowsPackageType=MSIX"
    $publish = "/t:Publish"
}

if($sampleName -eq "WinUIGallery")
{
    $sampleDir= "WinUIGallery"
    $publishProfile = "win-$arch.pubxml"
    if($configuration -eq "Release")
    {
        # PublishAot must be specified at restore, as it conditionally generates nuget.g.* imports
        $publish = "/p:PublishAot=true $publish"
    }
    if($unpackaged)
    {
        $configuration = "$configuration-unpackaged"
    }
}
else
{
    $sampleDir = $sampleName
    $publishProfile = "win10-$arch.pubxml"
}

$baseCommand = "msbuild.exe /p:platform=$arch /p:configuration=$configuration /restore /p:WindowsAppSdkPackageVersion=$windowsAppSdkVersion /p:UseStandalone=true /p:PublishProfile=$publishProfile $publish $muxFinalRelease $containedFlag"

$samplesRoot = Join-Path $env:repoRoot 'src\samples\legacy'
if ($sampleName -eq 'WinUIGallery') {
    $file = Join-Path $samplesRoot 'WinUIGallery\WinUIGallery.slnx'
} elseif (Test-Path -LiteralPath $sampleName -PathType Leaf) {
    $file = (Resolve-Path -LiteralPath $sampleName).Path
} else {
    $samplePath = Join-Path $samplesRoot $sampleDir
    $projects = @(Get-ChildItem -LiteralPath $samplePath -File -Recurse -ErrorAction SilentlyContinue |
        Where-Object { $_.BaseName -eq $sampleName -and $_.Extension -in '.csproj', '.vcxproj' })
    if ($projects.Count -ne 1) {
        throw "Specify the path to the MSBuild project for $sampleName."
    }
    $file = $projects[0].FullName
}

if (!(Test-Path -LiteralPath $file -PathType Leaf)) {
    throw "Sample project not found: $file"
}
$name = [IO.Path]::GetFileNameWithoutExtension($file)
$command = "$baseCommand $packageType `"$file`" /bl:`"Samples-$name-$arch-$configuration.binlog`""
Write-Output $command
Invoke-Expression $command
exit $LASTEXITCODE
