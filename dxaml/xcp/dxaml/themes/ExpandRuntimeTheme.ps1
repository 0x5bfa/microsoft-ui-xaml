# Copyright (c) Microsoft Corporation. All rights reserved. Licensed under the MIT License. See LICENSE in the project root for license information.

param(
    [Parameter(Mandatory = $true)][string]$TemplatePath,
    [Parameter(Mandatory = $true)][string]$ControlsSourcePath,
    [Parameter(Mandatory = $true)][string]$OutputPath
)

$ErrorActionPreference = "Stop"
$theme = [IO.File]::ReadAllText($TemplatePath)
$includePattern = '(?m)^    <!-- Include src/controls/(?<file>[\w]+/[\w.-]+\.xaml)#(?<style>[\w.-]+) -->'
$sectionPattern = '(?ms)^    <!-- Style: (?<style>[\w.-]+) -->\r?\n(?<body>.*?)(?=\r?\n(?:    <!-- Style: |</ResourceDictionary>))'
$dictionaries = @{}

# Copy the source text of each section back into its original position in the theme dictionary.
$expandedTheme = [regex]::Replace($theme, $includePattern, {
    param($include)

    $file = $include.Groups['file'].Value
    if (-not $dictionaries.ContainsKey($file)) {
        $path = Join-Path $ControlsSourcePath $file
        $styles = [Collections.Generic.Dictionary[string, string]]::new([StringComparer]::Ordinal)
        foreach ($match in [regex]::Matches([IO.File]::ReadAllText($path), $sectionPattern)) {
            $styles.Add($match.Groups['style'].Value, $match.Groups['body'].Value.TrimEnd([char[]]@(13, 10)))
        }
        $dictionaries[$file] = $styles
    }

    $style = $include.Groups['style'].Value
    if (-not $dictionaries[$file].ContainsKey($style)) {
        throw "Style $style was not found in $file"
    }
    $dictionaries[$file][$style]
})

[IO.File]::WriteAllText($OutputPath, $expandedTheme, [Text.UTF8Encoding]::new($true))
