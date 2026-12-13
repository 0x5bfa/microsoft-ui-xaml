# Copyright (c) Microsoft Corporation. All rights reserved.
# Licensed under the MIT License. See LICENSE in the project root for license information.

#requires -Version 7.4
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string] $Snapshot,
    [Parameter(Mandatory)][string] $Client,
    [Parameter(Mandatory)][string] $Candidate,
    [Parameter(Mandatory)][string] $Output,
    [switch] $FrozenM1Client
)
$ErrorActionPreference = 'Stop'
$Snapshot = (Resolve-Path -LiteralPath $Snapshot).Path
$Client = (Resolve-Path -LiteralPath $Client).Path
$Candidate = (Resolve-Path -LiteralPath "$Candidate\WinUI.Candidate.dll").Path
$Output = [IO.Path]::GetFullPath($Output)
$native = 'runtimes/win10-x64/native/'
$metadata = Get-Content "$Snapshot/product.json" -Raw | ConvertFrom-Json
if ($metadata.Machine -ne 'Amd64') { throw "Expected an x64 snapshot in $Snapshot" }
if (Test-Path -LiteralPath $Output) { throw "Use a new result directory: $Output" }

function Copy-VerifiedFile([string] $Path, [string] $Dest, [string] $Hash) {
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($Dest))
    Copy-Item -LiteralPath $Path -Destination $Dest
    if ((Get-FileHash -LiteralPath $Dest).Hash -cne $Hash) { throw "Hash mismatch: $Path" }
}

function Invoke-Client([string] $Name, [string[]] $Expected, [string[]] $Arguments) {
    $directory = "$Output\$Name"
    if (Test-Path "$directory\View.xaml") { throw 'Do not stage the XAML source' }
    Push-Location $directory
    try {
        $lines = @(& .\LegacyApp.exe @Arguments)
        $code = $LASTEXITCODE
        $lines | Set-Content "$Output\$Name.log"
        if ($code) { throw "LegacyApp ($Name) failed with $code. See $Output\$Name.log" }
        $loaded = @($lines -cmatch '^module ' | ForEach-Object { $_.Substring(7) })
        if ($loaded.Count -ne $Expected.Count) { throw "Missing module records for $Name" }
        $modules = foreach ($file in $Expected) {
            $path = (Resolve-Path -LiteralPath $file).Path
            if ($path -notin $loaded) { throw "Expected $path, loaded $loaded" }
            [ordered]@{
                Path = $path
                Version = [Diagnostics.FileVersionInfo]::GetVersionInfo($path).FileVersion
                Sha256 = (Get-FileHash -LiteralPath $path).Hash
            }
        }
        ConvertTo-Json -InputObject @($modules) | Set-Content "$Output\$Name.modules.json"
        if (($Name -eq 'old' -or !$FrozenM1Client) -and 'xbf Action 72 73 84 2' -cnotin $lines) { throw 'Missing XBF result' }
        $lines -cmatch '^result '
    } finally { Pop-Location }
}

foreach ($item in Get-Content "$Client\client.json" -Raw | ConvertFrom-Json) {
    if ($item.Name -cnotin 'LegacyApp.exe','View.xbf') { throw "Unexpected client file: $($item.Name)" }
    foreach ($run in 'old','candidate') {
        Copy-VerifiedFile "$Client\app\$($item.Name)" "$Output\$run\$($item.Name)" $item.Sha256
    }
}
foreach ($item in $metadata.Files) {
    if (!$item.Path.StartsWith($native, [StringComparison]::OrdinalIgnoreCase)) { continue }
    $relative = $item.Path.Substring($native.Length)
    if ($relative -match '(^|[\\/])\.\.([\\/]|$)') { throw "Invalid payload path: $relative" }
    Copy-VerifiedFile "$Snapshot\layout\$($item.Path)" "$Output\old\$relative" $item.Sha256
    # The unpackaged resource manager discovers the application PRI by this name.
    # Use the original controls PRI from the same verified package.
    if ($relative -eq 'Microsoft.UI.Xaml.Controls.pri' -and !$FrozenM1Client) {
        Copy-VerifiedFile "$Snapshot\layout\$($item.Path)" "$Output\old\resources.pri" $item.Sha256
    }
}
$old = @(Invoke-Client old @("$Output\old\Microsoft.UI.Xaml.dll", "$Output\old\Microsoft.UI.Xaml.Controls.dll") @())
$new = @(Invoke-Client candidate @($Candidate) @($Candidate))
$expected = @('result flyout 1 1 0 1 1 1 2', 'result content 1 1', 'result derived 1 1 1',
    'result pane 320 0', 'result brush 1 0.5')
if (!$FrozenM1Client) {
    $expected += @('result xbf-style 3 3 32 3', 'result xbf-template 35 69 103 1 1', 'result xbf-layout 72 18', 'result tree 1 1 1 1 0 1', 'result binding 22 42 1', 'result layout 29 52 22 48 16 29',
        'result peer 1 1 1', 'result override 1 1 37 15', 'result leaf 1 0', 'result selection 2 2 1 0 0',
        'result command CE 1 1', 'result toggle 1 0')
}
if (($old -join '|') -cne ($expected -join '|') -or ($old -join '|') -cne ($new -join '|')) {
    throw "Behavior mismatch for $($metadata.Channel). Old [$old], candidate [$new]"
}
function Test-InvalidXbf {
    $PSNativeCommandUseErrorActionPreference = $false
    $directory = "$Output\truncated"
    [void][IO.Directory]::CreateDirectory($directory)
    Copy-Item -LiteralPath "$Output\candidate\LegacyApp.exe" -Destination $directory
    $bytes = [IO.File]::ReadAllBytes("$Output\candidate\View.xbf")
    $metadataEnd = 12 + [BitConverter]::ToUInt32($bytes, 4)
    function Assert-Rejected([byte[]] $Invalid, [string] $Name) {
        [IO.File]::WriteAllBytes("$directory\View.xbf", $Invalid)
        $lines = @(& "$directory\LegacyApp.exe" $Candidate)
        $code = $LASTEXITCODE
        $lines | Set-Content "$directory\$Name.log"
        if ($code -ne 1 -or $lines[-1] -cnotmatch '^error 80070057 ') {
            throw "Expected E_INVALIDARG for invalid XBF ($Name). See $directory\$Name.log"
        }
    }
    foreach ($size in 0, 7, 19, 128, ($metadataEnd - 1), ($bytes.Length - 1)) {
        $part = [byte[]]::new($size)
        [array]::Copy($bytes, $part, $size)
        Assert-Rejected $part "$size"
    }
    # The root, dictionary, two styles and two templates have separate streams.
    $count = [BitConverter]::ToUInt32($bytes, $metadataEnd)
    if ($count -lt 6) { throw "Expected deferred XBF streams, got $count" }
    for ($index = 0; $index -lt $count; ++$index) {
        $invalid = $bytes.Clone()
        $record = $metadataEnd + 4 + 8 * $index
        [BitConverter]::GetBytes([uint32]::MaxValue).CopyTo($invalid, $record + 4)
        Assert-Rejected $invalid "stream-$index"
    }
    $invalid = $bytes.Clone()
    [BitConverter]::GetBytes([uint32]0).CopyTo($invalid, $metadataEnd + 12)
    Assert-Rejected $invalid 'overlap'
}
if (!$FrozenM1Client) { Test-InvalidXbf }
"Passed $($metadata.Channel) x64. Compared $($expected.Count) results from one client in separate processes. Frozen M1 client: $FrozenM1Client"
$old
