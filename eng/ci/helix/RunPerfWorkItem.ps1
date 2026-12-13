# Copyright (c) Microsoft Corporation.
# Licensed under the MIT License.

[CmdletBinding(DefaultParameterSetName = 'WorkItem')]
param(
    [Parameter(Mandatory, ParameterSetName = 'WorkItem')]
    [string]$ArgsFile,
    [Parameter(ParameterSetName = 'WorkItem')]
    [ValidateSet('/p:packaged', '/p:unpackaged')]
    [string]$PackageState,
    [Parameter(Mandatory, ParameterSetName = 'Training')]
    [switch]$PGO
)

$ErrorActionPreference = 'Stop'
if (!$env:HELIX_CORRELATION_PAYLOAD -or !$env:HELIX_WORKITEM_UPLOAD_ROOT) {
    throw 'Set HELIX_CORRELATION_PAYLOAD and HELIX_WORKITEM_UPLOAD_ROOT for this work item.'
}
$payload = (Get-Item -LiteralPath $env:HELIX_CORRELATION_PAYLOAD).FullName
$te = (Get-Item -LiteralPath (Join-Path $payload 'te.exe')).FullName
$profiles = Join-Path $payload 'pgc'
$destination = Join-Path $env:HELIX_WORKITEM_UPLOAD_ROOT 'pgc'
. (Join-Path $payload 'TaefHangWatchdog.ps1')

function New-TrainingArguments([string]$App, [string]$Modules, [int]$ActiveTime, [switch]$Unpackaged) {
    $state = if ($Unpackaged) { '/p:unpackaged' } else { '/p:packaged' }
    $launch = if ($Unpackaged) { "$App.exe" } else { "$($App)_6f07fta6qpts2!App" }
    $options = @(
        'Test\perf\legacy-tools\Microsoft.UI.Xaml.Tests.AppPerf.dll'
        '/unicodeOutput:false'
        $state
        "/p:AppToRun=$launch"
        "/p:SweepModules=$Modules"
        "/p:SweepOutput=$App.pgc"
        ('"/p:SweepOutputDir={0}"' -f $profiles)
        "/p:AppActiveTime=$ActiveTime"
        '/p:AppArgs='
    )
    if ($Unpackaged) { $options += '/p:RunAsCommandLine=true', "/p:BinaryDirPath=Test\perf\apps\$App\" }
    return $options -join ' '
}

if ($PGO) {
    $modules = 'Microsoft.UI.Xaml.dll!Microsoft.UI.Xaml.Controls.dll'
    $commands = @(
        New-TrainingArguments 'XamlPGO.HelloWorld.Cs' "$modules!WinUIEdit.dll" 40000
        New-TrainingArguments 'XamlPGO.CommonControls1' "$modules!Microsoft.UI.Xaml.Phone.dll" 15000
        New-TrainingArguments 'SimpleIslandApp' $modules 50000 -Unpackaged
    )
}
else {
    $commands = @((Get-Content -LiteralPath $ArgsFile -Encoding OEM -Raw).TrimEnd())
}

[void][IO.Directory]::CreateDirectory($profiles)
[void][IO.Directory]::CreateDirectory($destination)
$firstFailure = 0
Push-Location -LiteralPath $payload
try {
    foreach ($command in $commands) {
        $state = $PackageState
        if (!$state) {
            if ($command -notmatch '(?:^|\s)(/p:(?:un)?packaged)(?=\s|$)') { throw 'Missing /p:packaged or /p:unpackaged.' }
            $state = $Matches[1]
        }
        if ($state -eq '/p:packaged') {
            & .\TestPass-OneTimeMachineSetupCore.ps1 -IfNeeded -Performance -ErrorAction Stop
        }

        # Keep earlier scenarios in the upload directory. Only clear the previous
        # sweep's profiles from the correlation payload.
        Get-ChildItem -LiteralPath $profiles -File -Filter '*.pgc' | Remove-Item -Force
        Write-Host "$te $command"
        $result = Invoke-BoundedCommand -FilePath $te -Arguments $command
        if (!$firstFailure -and $result.ExitCode) { $firstFailure = $result.ExitCode }
        Get-ChildItem -LiteralPath $profiles -File -Filter '*.pgc' | Copy-Item -Destination $destination -Force
    }
}
finally { Pop-Location }
exit $firstFailure
