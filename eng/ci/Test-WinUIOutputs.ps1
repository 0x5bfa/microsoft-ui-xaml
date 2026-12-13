# Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#Requires -Version 7.4
[CmdletBinding(DefaultParameterSetName='Record')]
param(
    [Parameter(Mandatory)][string] $Build,
    [Parameter(Mandatory,ParameterSetName='Record')][string] $Record,
    [Parameter(Mandatory,ParameterSetName='Compare')][string] $Compare,
    [Parameter(Mandatory,ParameterSetName='Tests')][string[]] $TestRun,
    [string] $Reference
)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$Build = (Resolve-Path -LiteralPath $Build).Path

function Assert-Equal($Expected, $Actual, $Label) {
    $diff = Compare-Object -ReferenceObject @($Expected) -DifferenceObject @($Actual) -CaseSensitive
    if ($diff) { throw "$Label differs: $($diff | Select-Object -First 10 | Out-String)" }
}

if ($TestRun) {
    # Independent of discovery, so a case lost by both runners still fails.
    $expected = @(
        'Sample'
        'ManagedIndexes','NativeDescriptors','IncrementalGeneration','InvalidInputsAreAtomic'
        foreach ($case in 'values','factories','ownership','brushes','tracker','deferred') { 'Core ("{0}")' -f $case }
        foreach ($case in 'values','layout','input','automation','controls','roots') { 'Integration ("{0}")' -f $case }
        foreach ($client in 'LifetimeTests','LegacyTests') {
            foreach ($mode in 'managed','native','derived') {
                foreach ($owner in 'managed','native') { 'Lifetime ("{0}","{1}","{2}")' -f $client,$mode,$owner }
            }
        }
    )
    foreach ($run in $TestRun) {
        $trx = [xml](Get-Content -LiteralPath "$Build\results\$run.trx" -Raw)
        $tests = @($trx.TestRun.Results.UnitTestResult)
        Assert-Equal $expected $tests.testName $run
        if ($tests.Where({ $_.outcome -cne 'Passed' })) { throw "Failed or skipped tests in $run" }
        "$run passed all $($tests.Count) expected tests."
    }
    return
}

$tool = "$Build\bin\WinUI.CodeGen\WinUI.CodeGen.dll"
$temporary = [IO.Path]::GetTempFileName()
function Get-Surface($Mode, $File) {
    dotnet $tool $Mode $File $temporary
    (Get-FileHash -LiteralPath $temporary).Hash
}

# PE timestamps, PDB paths and WinMD MVIDs are not contracts.
function Get-Manifest {
    foreach ($name in 'candidate\CandidateTests.exe','candidate\IntegrationTests.exe',
             'bin\WinUI.Compiler\XamlCompiler.exe','bin\Candidate\Candidate.exe','bin\WinUI.Tests\WinUI.Tests.dll',
             'bin\LifetimeTests\LifetimeTests.exe','bin\LegacyTests\LegacyTests.exe','bin\Projection\Microsoft.WinUI.dll',
             'client\app\IslandApp.exe','client\app\LegacyApp.exe') {
        if (!(Test-Path -LiteralPath "$Build\$name" -PathType Leaf)) { throw "Missing $name" }
        $name
    }
    foreach ($name in 'WinUI.Candidate.dll','WinUI.TestHost.dll') {
        "$name $(Get-Surface exports "$Build\candidate\$name")"
    }
    foreach ($set in 'core','public','internal') {
        $files = Get-ChildItem "$Build\metadata\$set" -File -Filter *.winmd
        $count = if ($set -eq 'core') { 5 } else { 6 }
        if ($files.Count -ne $count) { throw "Unexpected $set WinMD inventory" }
        foreach ($file in $files) {
            $hash = Get-Surface contract $file.FullName
            if ($Reference -and $set -ne 'core') {
                $old = if ($set -eq 'internal') { 'private' } else { 'public' }
                if ($hash -cne (Get-Surface contract "$Reference\$old\$($file.Name)")) { throw "Changed $set contract $file" }
            }
            "$set\$($file.Name) $hash"
        }
    }
    foreach ($path in 'candidate\mux','candidate\gen','candidate\deps','candidate\stubs',
             'obj\Projection\Generated Files\CsWinRT','bin\WinUI.Compiler\x64\GenXbf.dll',
             'bin\Candidate\System\ThemeResources.xbf','client\app\View.xbf','client\app\Scene.xbf','client\app\Custom.xbf') {
        $files = @(Get-ChildItem -LiteralPath "$Build\$path" -Recurse -File)
        if (!$files) { throw "No output at $path" }
        foreach ($file in $files) {
            "$([IO.Path]::GetRelativePath($Build,$file.FullName)) $((Get-FileHash -LiteralPath $file.FullName).Hash)"
        }
    }
}
try {
    $current = @(Get-Manifest | Sort-Object)
    if ($Record) { $current | Set-Content -LiteralPath $Record }
    else { Assert-Equal (Get-Content -LiteralPath $Compare) $current 'Build outputs' }
    "Verified $($current.Count) output records for $Build."
} finally {
    Remove-Item -LiteralPath $temporary
}
