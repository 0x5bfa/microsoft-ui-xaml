# Copyright (c) Microsoft Corporation. All rights reserved.
# Licensed under the MIT License. See LICENSE in the project root for license information.

#requires -Version 7.4
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string] $ProductRoot,
    [Parameter(Mandatory)][string] $Output
)
$ErrorActionPreference = 'Stop'
$r = (Resolve-Path -LiteralPath $ProductRoot).Path
$out = [IO.Path]::GetFullPath($Output)
if (Test-Path -LiteralPath $out) { throw "Use a fresh staging directory: $out" }
$bin = "$r\BuildOutput\bin\amd64chk"
# Follow test/CreateTestPayload.ps1. Some tests locate the product, mocks
# and GenXbf relative to the TAEF host, others relative to the test module.
[void](New-Item -Type Directory "$out\Test\GenXbfValidation")
Copy-Item "$r\packages\Microsoft.Taef.10.100.251104001\build\Binaries\x64\*" -Destination "$out" -Recurse
Copy-Item "$bin\Product\*.dll" -Destination $out
Copy-Item "$bin\Product\*.dll","$bin\Product\*.winmd","$bin\Test\*.dll","$bin\Test\*.winmd" -Destination "$out\Test" -Force
Copy-Item "$bin\Test\AppAnalysis","$bin\Test\resources","$bin\Product\Microsoft.UI.Xaml" -Destination "$out\Test" -Recurse
Copy-Item "$bin\Test\GenericXaml\generic.xaml","$bin\Test\GenericXaml\split\*","$r\BuildOutput\bin\GenXbf\x64\GenXbf.dll" -Destination "$out\Test\GenXbfValidation"
$tests = @(Get-ChildItem "$out\Test" -File -Filter 'Microsoft.UI.Xaml.Tests.Isolated*.dll' | ForEach-Object Name)
if (!$tests.Count) { throw "No isolated tests found under $bin\Test" }
$tests | Set-Content "$out\assemblies.txt"
$savedPath = $env:Path
Push-Location "$out\Test"
try {
    $env:Path = "$out\Test\AppAnalysis;$out;$out\Test;$env:Path"
    $PSNativeCommandUseErrorActionPreference = $false
    & "$out\te.exe" @tests /logOutput:Low /TestTimeout:60000 *> "$out\result.log"
    $code = $LASTEXITCODE
    Get-Content "$out\result.log" -Tail 4
    if ($code) { throw "TAEF returned $code. See $out\result.log" }
} finally {
    $env:Path = $savedPath
    Pop-Location
}
