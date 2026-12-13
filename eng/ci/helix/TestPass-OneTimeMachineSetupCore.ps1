# Copyright (c) Microsoft Corporation.
# Licensed under the MIT License.

# Run only on the disposable test machine, never while staging the payload.
[CmdletBinding()]
param(
    [string]$Platform = $env:testbuildplatform,
    [switch]$IfNeeded,
    [switch]$Performance
)

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$marker = if ($Performance) { 'pgosetupcomplete.txt' } else { 'setupcomplete.txt' }
$marker = Join-Path $PSScriptRoot $marker
if ($IfNeeded -and (Test-Path -LiteralPath $marker -PathType Leaf)) {
    Write-Host 'Setup already complete on this machine.'
    return
}

if (!$Platform) {
    $config = Join-Path $PSScriptRoot 'buildconfig.json'
    $Platform = if (Test-Path -LiteralPath $config) {
        (Get-Content -LiteralPath $config -Raw | ConvertFrom-Json).Platform
    } else { 'x86' }
}
if ($Platform -in 'amd64', 'Win32') {
    $Platform = if ($Platform -eq 'amd64') { 'x64' } else { 'x86' }
}
if ($Platform -notin 'x86', 'x64', 'arm64', 'arm64ec') { throw "Unsupported test platform: $Platform" }
$redistPlatform = if ($Platform -eq 'arm64ec') { 'x64' } else { $Platform }
$redist = Join-Path $PSScriptRoot "vc_redist.$redistPlatform.exe"
$desktopInstaller = Join-Path $PSScriptRoot 'dotnet-windowsdesktop-runtime-installer.exe'
$required = if ($Performance) { 'WinUITest.cer', 'Test\perf\apps' } else { 'Install-TestAppDependencies.ps1', 'dotnet-windowsdesktop-runtime-installer.exe' }
foreach ($file in @("vc_redist.$redistPlatform.exe") + $required) {
    if (!(Test-Path -LiteralPath (Join-Path $PSScriptRoot $file))) { throw "Missing Helix dependency: $file" }
}

function Set-TestRegistryValue {
    & reg.exe add @args
    if ($LASTEXITCODE -ne 0) { throw "Failed to configure the test registry: $args" }
}

function Install-TestRuntime([string]$Path, [string]$Arguments) {
    $process = Start-Process -FilePath $Path -ArgumentList $Arguments -Wait -PassThru -WindowStyle Hidden
    # 1638 indicates an existing runtime and 3010 indicates success with reboot required.
    if ($process.ExitCode -notin 0, 1638, 3010) { throw "Installer $Path exited with $($process.ExitCode)." }
}

function Add-TestCertificate([string]$Path) {
    & certutil.exe -addstore TrustedPeople $Path
    if ($LASTEXITCODE -ne 0) { throw "Failed to install test certificate '$Path'." }
}

function Initialize-PerformanceApps {
    Set-TestRegistryValue HKLM\SOFTWARE\Microsoft\WinUI\XAML /v ErrorLogDirectory /t REG_SZ /d C:\ProductErrorLogs /f
    Add-TestCertificate (Join-Path $PSScriptRoot 'WinUITest.cer')
    Get-AppxPackage -Name 'XamlPGO*' | ForEach-Object { Remove-AppxPackage $_.PackageFullName }
    foreach ($app in Get-ChildItem -LiteralPath (Join-Path $PSScriptRoot 'Test\perf\apps') -Directory) {
        $installer = Join-Path $app.FullName 'Add-AppDevPackage.ps1'
        if (Test-Path -LiteralPath $installer -PathType Leaf) { & $installer -Force }
    }
}

function Initialize-TestMachine {
    Set-TestRegistryValue HKLM\System\CurrentControlSet\Control\Network\NewNetworkWindowOff /f
    Stop-Process -Name explorer -ErrorAction SilentlyContinue
    if (!(Get-Process -Name explorer -ErrorAction SilentlyContinue)) { Start-Process explorer.exe -WindowStyle Hidden }

    # Keep interactive applications from taking focus during UI tests.
    $backgroundApps = 'Microsoft.Photos', 'WinStore.App', 'SkypeApp', 'SkypeBackgroundHost',
        'dhandler', 'YourPhone', 'SurfaceAppDt', 'TextInputHost', 'WebViewHost'
    Stop-Process -Name $backgroundApps -Force -ErrorAction SilentlyContinue
    & (Join-Path $PSScriptRoot 'Install-TestAppDependencies.ps1') -Platform $Platform -PayloadRoot $PSScriptRoot
    if ($env:HELIX_CORRELATION_PAYLOAD) {
        foreach ($package in '*Skype*', '*Windows.Photos*') {
            Get-AppxPackage -Name $package | ForEach-Object { Remove-AppxPackage $_.PackageFullName }
        }
    }

    Set-TestRegistryValue HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\WinUI\XAML /v UsePrivateHeap /t REG_DWORD /d 1 /f /reg:32
    Set-TestRegistryValue HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\WinUI\XAML /v UsePrivateHeap /t REG_DWORD /d 1 /f /reg:64
    Set-TestRegistryValue HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\WinUI\XAML /v ErrorLogDirectory /t REG_SZ /d C:\ProductErrorLogs /f /reg:32
    Set-TestRegistryValue HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\WinUI\XAML /v ErrorLogDirectory /t REG_SZ /d C:\ProductErrorLogs /f /reg:64
    Set-TestRegistryValue "HKEY_CURRENT_USER\Keyboard Layout\Toggle" /v "Layout Hotkey" /t REG_SZ /d 3 /f /reg:32
    Set-TestRegistryValue "HKEY_CURRENT_USER\Keyboard Layout\Toggle" /v "Layout Hotkey" /t REG_SZ /d 3 /f /reg:64

    # UWP window creation has been disabled. To enable it using runtime feature, we use this regkey
    Set-TestRegistryValue HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\WinUI\XAML /v EnableUWPWindow /t REG_DWORD /d 1 /f /reg:32
    Set-TestRegistryValue HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\WinUI\XAML /v EnableUWPWindow /t REG_DWORD /d 1 /f /reg:64

    # Only trust the signer on this machine's test packages.
    $packages = '*.appx', '*.appxbundle', '*.msix', '*.msixbundle'
    foreach ($installer in Get-ChildItem -Path "$PSScriptRoot\*" -File -Recurse -Include $packages) {
        $certificate = (Get-AuthenticodeSignature -LiteralPath $installer.FullName).SignerCertificate
        if (!$certificate) { throw "Missing signer for $($installer.FullName)." }
        $path = [IO.Path]::GetTempFileName()
        try {
            [IO.File]::WriteAllBytes($path, $certificate.Export([Security.Cryptography.X509Certificates.X509ContentType]::Cert))
            Add-TestCertificate $path
        }
        finally { Remove-Item -LiteralPath $path -Force }
    }

    $log = Join-Path $PSScriptRoot 'dotnetinstalllog.txt'
    try {
        Install-TestRuntime $desktopInstaller '/quiet /install /norestart /log dotnetinstalllog.txt'
    }
    finally {
        if (Test-Path -LiteralPath $log) {
            Get-Content -LiteralPath $log
            if ($env:HELIX_WORKITEM_UPLOAD_ROOT) { Copy-Item -LiteralPath $log -Destination $env:HELIX_WORKITEM_UPLOAD_ROOT -Force }
        }
    }
}

function Remove-PreviousTestApps {
    Param([string[]]$appsToUninstall)

    foreach($pkgName in $appsToUninstall)
    {
        foreach($pkg in (Get-AppxPackage $pkgName).PackageFullName)
        {
            Write-Output "Removing: $pkg"
            Remove-AppxPackage $pkg
        }

        # Sometimes an app can get into a state where it is no longer returned by Get-AppxPackage, but it is still present
        # which prevents other versions of the app from being installed.
        # To handle this, we can directly call Remove-AppxPackage against the full name of the package. However, without
        # Get-AppxPackage to find the PackageFullName, we just have to manually construct the name.
        foreach ($publisherHashes in @("8wekyb3d8bbwe", "6f07fta6qpts2"))
        {
            $packageFullName = "$($pkgName)_1.0.0.0_$($redistPlatform)__$publisherHashes"
            Write-Host "Removing $packageFullName if installed"
            $removeErrors = @()
            Remove-AppxPackage $packageFullName -ErrorVariable removeErrors -ErrorAction SilentlyContinue
            if($removeErrors)
            {
                foreach($errorRecord in @($removeErrors))
                {
                    $message = $errorRecord.Exception.Message
                    $packageIsAbsent =
                        ($message -match "0x80073CF1") -or
                        (($message -match "0x80073D19") -and
                         ($message -match "current user.*does not have.*installed"))
                    if($packageIsAbsent)
                    {
                        Write-Host "$packageFullName is not installed for the current user."
                    }
                    else
                    {
                        Write-Error -ErrorRecord $errorRecord
                    }
                }
            }
            else
            {
                Write-Host "Successfully removed $packageFullName"
            }
        }
    }
}

function Set-TestDumpPolicy {
    # Windows Error Reporting reads the native registry view, even for x86 test hosts.
    $view = if ([Environment]::Is64BitOperatingSystem) { 'Registry64' } else { 'Registry32' }
    $machine = [Microsoft.Win32.RegistryKey]::OpenBaseKey('LocalMachine', $view)
    $dumpFolder = if ($env:HELIX_DUMP_FOLDER) { $env:HELIX_DUMP_FOLDER } else { 'C:\dumps' }
    $namesOfProcessesForDumpCollection = @(
        "MUXControlsTestApp.exe",
        "MUXControlsTestApp.TAEF.Desktop.exe",
        "IXMPTestApp.exe",
        "NugetPackageTestApp.exe",
        "NugetPackageTestAppCX.exe",
        "te.exe",
        "te.processhost.exe",
        "AppThatUsesMUXIndirectly.exe",
        "taefhostapp.exe",
        "TaefHostAppManaged.exe",
        "AppUIBasics.exe",
        "WinUIGallery.Desktop.exe",
        "WinUICsDesktopSampleApp.exe",
        "WinUICppDesktopSampleApp.exe",
        "WinUICppIslandsSampleApp.exe",
        "DisableXamlGeneratedMainCs.exe",
        "DisableXamlGeneratedMainNoCtorCs.exe",
        "DisableXamlGeneratedMainCpp.exe",
        "DisableXamlGeneratedMainNoCtorCpp.exe")
    try {
        foreach ($name in $namesOfProcessesForDumpCollection) {
            $path = "Software\Microsoft\Windows\Windows Error Reporting\LocalDumps\$name"
            if ($env:HELIX_DISABLE_CRASH_DUMPS -eq 'True') {
                $machine.DeleteSubKeyTree($path, $false)
                continue
            }
            $key = $machine.CreateSubKey($path)
            try {
                $key.SetValue('DumpFolder', $dumpFolder, 'ExpandString')
                $key.SetValue('DumpType', 2, 'DWord')
                $key.SetValue('DumpCount', 3, 'DWord')
            }
            finally { $key.Dispose() }
        }
    }
    finally { $machine.Dispose() }
}

Push-Location -LiteralPath $PSScriptRoot
try {
    Set-TestRegistryValue HKLM\Software\Policies\Microsoft\Windows\Appx /v AllowDevelopmentWithoutDevLicense /t REG_DWORD /d 1 /f
    if ($Performance) { Initialize-PerformanceApps } else { Initialize-TestMachine }
    Install-TestRuntime $redist '/install /quiet /norestart'
    if (!$Performance) {
        Write-Host "Uninstall any of our test apps that may have been left over from previous test runs"
        Remove-PreviousTestApps -appsToUninstall @("NugetPackageTestApp",
            "NugetPackageTestAppCX",
            "IXMPTestApp",
            "MUXControlsTestApp",
            "MUXControlsTestApp.Desktop",
            "WinUICsDesktopSampleApp",
            "Microsoft.WinUIGallery.UWP.WinUI3Preview",
            "Microsoft.WinUIGallery.Desktop.WinUI3Prev",
            "Microsoft.WinUI3ControlsGallery.UWP",
            "Microsoft.WinUI3ControlsGallery.Debug",
            "Microsoft.WinUI3ControlsGallery",
            "WinUICppDesktopSampleApp",
            "WinUICppIslandsSampleApp",
            "DisableXamlGeneratedMainCs",
            "DisableXamlGeneratedMainNoCtorCs",
            "DisableXamlGeneratedMainCpp",
            "DisableXamlGeneratedMainNoCtorCpp")
        Set-TestDumpPolicy
    }
    # Explicit machine pre-run and the first work item share the same marker.
    Set-Content -LiteralPath $marker -Value 'done'
}
finally { Pop-Location }
