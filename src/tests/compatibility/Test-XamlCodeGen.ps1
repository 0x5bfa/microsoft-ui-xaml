# Copyright (c) Microsoft Corporation. All rights reserved.
# Licensed under the MIT License. See LICENSE in the project root for license information.

#Requires -Version 7.4
[CmdletBinding()]
param([Parameter(Mandatory)] [string] $Candidate)
$ErrorActionPreference = 'Stop'
$Candidate = (Resolve-Path -LiteralPath $Candidate).Path
$root = (Resolve-Path "$PSScriptRoot\..\..\..").Path
$tool = Join-Path (Split-Path $Candidate) "bin\WinUI.CodeGen\WinUI.CodeGen.dll"
$settings = Get-Content "$Candidate\config.json" -Raw | ConvertFrom-Json
$test = Join-Path $Candidate "validation/$([guid]::NewGuid().ToString('N'))"
[void][IO.Directory]::CreateDirectory($test)
$settings.Output = "$test\generated"

function Invoke-Generation([string] $Failure) {
    $PSNativeCommandUseErrorActionPreference = $false
    $settings | ConvertTo-Json -Depth 6 | Set-Content "$test\config.json" -Encoding utf8NoBOM
    $result = dotnet $tool generate "$test\config.json" 2>&1
    if ($Failure) {
        if (!$LASTEXITCODE -or "$result" -notmatch $Failure) { throw "Expected $Failure, got $result" }
    } elseif ($LASTEXITCODE) { throw "Generation failed: $result" }
}

function Get-Outputs([string] $Path, [switch] $Timestamps) {
    (Get-ChildItem $Path -File | Sort-Object Name | ForEach-Object {
        $suffix = if ($Timestamps) { $_.LastWriteTimeUtc.Ticks } else { (Get-FileHash $_).Hash }
        "$($_.Name) $suffix"
    }) -join [Environment]::NewLine
}

Invoke-Generation
$clean = Get-Outputs $settings.Output
$stamp = Get-Outputs $settings.Output -Timestamps
if ($clean -cne (Get-Outputs "$Candidate\mux")) { throw 'Non-reproducible clean output' }
$indexSource = Get-Content "$($settings.Output)\WinUI.XbfIndexes.g.cs" -Raw
$probe = @'
namespace WinUI.Xaml.Compiler
{
    public static class XbfIndexTest
    {
        public static void Verify()
        {
            if (XbfTypeIndex.Id("Button") != 540 || XbfTypeIndex.Name(540) != "Button" ||
                XbfTypeIndex.Id("DataPackage_Deleted0") != 0 || XbfTypeIndex.Name(15) != null ||
                XbfPropertyIndex.Id("Button_Flyout") != 1156 || XbfPropertyIndex.Name(1156) != "Button_Flyout" ||
                XbfPropertyIndex.Name(ushort.MaxValue) != null)
                throw new System.InvalidOperationException("Inconsistent managed stable indexes");
        }
    }
}
'@
$type = Add-Type -TypeDefinition ($indexSource + [Environment]::NewLine + $probe) -PassThru |
    Where-Object Name -eq XbfIndexTest
$type::Verify()
Invoke-Generation
if ($stamp -cne (Get-Outputs $settings.Output -Timestamps)) { throw 'Unchanged outputs were rewritten' }

$button = Get-Content "$($settings.Output)\Controls.Button.mux.g.h" -Raw
if (!$button.Contains('L"Microsoft.UI.Xaml.Controls.Button", L"Flyout", 540, 1156, true, false, true')) {
    throw 'Wrong Flyout descriptor, stable number or flags'
}

$events = Get-Content "$($settings.Output)\UIElement.mux.g.h" -Raw
if (!$events.Contains('event_id<winrt::Microsoft::UI::Xaml::Input::KeyEventHandler>(L"Microsoft.UI.Xaml.UIElement.KeyDown")') -or
    !$events.Contains('event_id<winrt::Microsoft::UI::Xaml::Input::PointerEventHandler>(L"Microsoft.UI.Xaml.UIElement.PointerWheelChanged")') -or
    $events -match 'RoutedEvent \w+Event\(\) \{ throw') {
    throw 'Routed event identifiers must use the delegate type declared in the projection'
}

$types = Get-Content "$($settings.Output)\WinUI.xbf.g.inl" -Raw
$collections = Get-Content "$($settings.Output)\WinUI.collections.g.inl" -Raw
if (!$types.Contains('case 442: return construct<winrt::Microsoft::UI::Xaml::Controls::Grid>();') -or
    !$types.Contains('case 540: return construct<winrt::Microsoft::UI::Xaml::Controls::Button>();') -or
    !$collections.Contains('case 648: return owner.as<winrt::Microsoft::UI::Xaml::Controls::Panel>().Children();')) {
    throw 'Wrong XBF constructor or collection getter'
}
$setters = Get-Content "$($settings.Output)\WinUI.objectSetters.g.inl" -Raw
$typeSetters = Get-Content "$($settings.Output)\WinUI.typeSetters.g.inl" -Raw
if (!$collections.Contains('case 404: return owner.as<winrt::Microsoft::UI::Xaml::FrameworkElement>().Resources();') -or
    !$typeSetters.Contains('case 359: owner.as<winrt::Microsoft::UI::Xaml::Controls::ControlTemplate>().TargetType(value);') -or
    !$setters.Contains('case 506: owner.as<winrt::Microsoft::UI::Xaml::Controls::Border>().Child(') -or
    $setters.Contains('BorderBrushProtected')) {
    throw 'Incorrect projection access for XBF resource dictionaries or templates'
}
$grid = $settings.Components | Where-Object Name -eq 'Microsoft.UI.Xaml.Controls.Grid'
$implemented = $grid.Implemented
$grid.Implemented = @($implemented) + 'UnrecognizedGridMember'
Invoke-Generation 'no matching method UnrecognizedGridMember'
$grid.Implemented = $implemented

$items = $settings.Components
$settings.Components = @($items | Where-Object Name -ne 'Microsoft.UI.Xaml.Controls.NavigationView')
Invoke-Generation
if (Test-Path "$($settings.Output)\Controls.NavigationView.mux.g.h") { throw 'Orphaned header' }
$settings.Components = $items
Invoke-Generation
if ($clean -cne (Get-Outputs $settings.Output)) { throw 'Incremental output differs' }

$pair = $settings.Pairs[0]
$contract = $pair.Contract
$pair.Contract = $pair.Authoring
Invoke-Generation 'Unexpected authoring type'
$pair.Contract = $contract
$authoring = $pair.Authoring
$pair.Authoring = $settings.Pairs[1].Authoring
Invoke-Generation 'Authoring changes the public contract'
$pair.Authoring = $authoring
$settings.AllowIncompleteSurface = $false
Invoke-Generation 'No implementation for'
$settings.AllowIncompleteSurface = $true
$settings.Tables = $test
Copy-Item "$root\dxaml\xcp\tools\XCPTypesAutoGen\XamlGen\StableXbf*Indexes.g.csv" $test
Add-Content "$test\StableXbfPropertyIndexes.g.csv" 'Button_Flyout,Button_Flyout,1156'
Invoke-Generation 'Invalid XBF Property entry'
[IO.File]::WriteAllText("$test\StableXbfPropertyIndexes.g.csv", '')
Invoke-Generation 'Missing XBF Property sentinel'
if ($clean -cne (Get-Outputs $settings.Output)) { throw 'Failed validation modified previous outputs' }
'Generation, regeneration, removal, contract and stable-index checks passed.'
