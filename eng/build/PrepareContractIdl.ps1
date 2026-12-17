# Copyright (c) Microsoft Corporation. Licensed under the MIT License.
param(
    [Parameter(Mandatory = $true)][string] $Repository,
    [Parameter(Mandatory = $true)][string] $OutputDirectory
)

$ErrorActionPreference = 'Stop'
$repositoryRoot = (Resolve-Path -LiteralPath $Repository).Path
$outputRoot = [IO.Path]::GetFullPath($OutputDirectory)
$legacyRoot = Join-Path $repositoryRoot 'eng/projection/idl'
$controlsRoot = Join-Path $repositoryRoot 'src/controls'
$supportPath = Join-Path $controlsRoot 'MuxcIdlSupport.idl'
$sources = @{}
$controlNamespaces = @{}
$fragments = @{}
$byteOrderMarks = @{}
$namespaceAliases = @{}

$imports = [regex]::new('(?m)^[ \t]*import[ \t]+"[^"\r\n]+";[ \t]*\r?\n')
$supportInclude = [regex]::new('(?m)^[ \t]*#include[ \t]+"[^"\r\n]*MuxcIdlMacros\.h"[ \t]*\r?\n')
$outerNamespace = [regex]::new('(?s)\Anamespace\s+(?<name>[\w.]+)\s*\{\r?\n(?<body>.*)\r?\n\}\s*\z')
$includePattern = '^[ \t]*(?:#[ \t]*include|//[ \t]*WinMD include)[ \t]+["<](?<include>[^"\r\n>]+)[">]'
$importPattern = '^[ \t]*import[ \t]+"(?<import>[^"\r\n]+)";'
$namespacePattern = '\bnamespace[ \t]+(?<namespace>[\w.]+)(?=\s*\{)'
$tokens = [regex]::new("(?m)$includePattern|$importPattern|^[ \t]*#[^\r\n]*|//[^\r\n]*|/\*(?s:.*?)\*/|" +
    '"(?:[^"\\]|\\.)*"|' + $namespacePattern + '|[{}]')

function Resolve-IdlPath([string] $File, [string] $Name) {
    foreach ($directory in @([IO.Path]::GetDirectoryName($File), $repositoryRoot, $legacyRoot)) {
        $path = [IO.Path]::GetFullPath((Join-Path $directory $Name))
        if ($sources.ContainsKey($path)) { return $path }
    }
    return $null
}

function Get-FragmentPath([string] $Path) {
    return [IO.Path]::ChangeExtension($sources[$Path], '.fragment.idl')
}

function Write-Idl([string] $Path, [string] $Content, [bool] $HasBom) {
    [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($Path)) | Out-Null
    [IO.File]::WriteAllText($Path, $Content, [Text.UTF8Encoding]::new($HasBom))
}

foreach ($directory in @('src', 'eng/projection')) {
    foreach ($source in Get-ChildItem -LiteralPath (Join-Path $repositoryRoot $directory) -Recurse -File -Filter '*.idl') {
        $relativePath = $source.FullName.Substring($repositoryRoot.TrimEnd('\', '/').Length + 1)
        $sources[$source.FullName] = Join-Path $outputRoot $relativePath
    }
}
foreach ($alias in [regex]::Matches([IO.File]::ReadAllText($supportPath), '(?m)^#define[ \t]+(MU_\w+_NAMESPACE)[ \t]+([\w.]+)')) {
    $namespaceAliases[$alias.Groups[1].Value] = $alias.Groups[2].Value
}

# Controls sources own their namespace and imports. The aggregate already provides
# their import context and keeps its original declaration and include order.
$standaloneMarker = "// Imports for this source are resolved by PrepareContractIdl.ps1 during aggregation."
$prepared = @{}
foreach ($file in $sources.Keys) {
    $text = [IO.File]::ReadAllText($file)
    if ($text.StartsWith($standaloneMarker, [StringComparison]::Ordinal) -and $imports.IsMatch($text)) {
        $text = $supportInclude.Replace($imports.Replace($text.Substring($standaloneMarker.Length), ''), '').TrimStart()
        $envelope = $outerNamespace.Match($text.TrimEnd())
        if ($envelope.Success) {
            $controlNamespaces[$file] = $envelope.Groups['name'].Value
        }
    }
    $prepared[$file] = $text
}

foreach ($file in $sources.Keys) {
    $scope = [Collections.Generic.List[string]]::new()
    $state = @{ Pending = '' }
    # A WinMD include marks the original position of a declaration supplied by a source import.
    $result = $tokens.Replace($prepared[$file], [Text.RegularExpressions.MatchEvaluator]{
        param($match)
        if ($match.Groups['namespace'].Success) {
            $name = $match.Groups['namespace'].Value
            $state.Pending = if ($namespaceAliases.ContainsKey($name)) { $namespaceAliases[$name] } else { $name }
        } elseif ($match.Value -eq '{') {
            $scope.Add($state.Pending)
            $state.Pending = ''
        } elseif ($match.Value -eq '}' -and $scope.Count -gt 0) {
            $scope.RemoveAt($scope.Count - 1)
        } elseif ($match.Groups['import'].Success) {
            $dependency = Resolve-IdlPath $file $match.Groups['import'].Value
            if ($dependency) {
                return 'import "' + $sources[$dependency].Replace('\', '/') + '";'
            }
        } elseif ($match.Groups['include'].Success) {
            $name = $match.Groups['include'].Value
            $dependency = Resolve-IdlPath $file $name
            if ($dependency) {
                $target = $sources[$dependency]
                $enclosing = ''
                for ($index = $scope.Count - 1; $index -ge 0; --$index) {
                    if ($scope[$index]) {
                        $enclosing = $scope[$index]
                        break
                    }
                }
                if ($enclosing -and $controlNamespaces.ContainsKey($dependency)) {
                    if ($controlNamespaces[$dependency] -cne $enclosing) {
                        throw "$file includes $dependency inside namespace $enclosing, but it declares $($controlNamespaces[$dependency])."
                    }
                    $target = Get-FragmentPath $dependency
                    $fragments[$dependency] = $true
                }
                return '#include "' + $target.Replace('\', '/') + '"'
            }
            if ($match.Value -match '^[ \t]*//') {
                throw "$file references an unknown WinMD include: $name"
            }
            $local = Join-Path ([IO.Path]::GetDirectoryName($file)) $name
            if ([IO.File]::Exists($local)) {
                return '#include "' + [IO.Path]::GetFullPath($local).Replace('\', '/') + '"'
            }
        }
        return $match.Value
    })
    $raw = [IO.File]::ReadAllBytes($file)
    $hasBom = $raw.Length -ge 3 -and $raw[0] -eq 239 -and $raw[1] -eq 187 -and $raw[2] -eq 191
    $byteOrderMarks[$file] = $hasBom
    Write-Idl $sources[$file] $result $hasBom
}

foreach ($file in $fragments.Keys) {
    $text = [IO.File]::ReadAllText($sources[$file])
    $envelope = $outerNamespace.Match($text.Trim())
    if (!$envelope.Success) {
        throw "Cannot extract declarations in $($controlNamespaces[$file]) from $file."
    }
    Write-Idl (Get-FragmentPath $file) ($envelope.Groups['body'].Value + "`r`n") $byteOrderMarks[$file]
}
