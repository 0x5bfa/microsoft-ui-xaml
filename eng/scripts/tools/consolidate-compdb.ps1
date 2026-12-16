# Copyright (c) Microsoft Corporation. Licensed under the MIT License.
param(
    [string]$Directory = '.',
    [string]$OutputPath = 'compile_commands.json'
)

$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath $Directory).Path
$fragments = @(Get-ChildItem -LiteralPath $root -Recurse -File |
    Where-Object { ($_.Directory.Name -eq 'compile-commands' -and $_.Extension -eq '.json') -or
        $_.Name -like 'compdb_*.json.tmp' } |
    Sort-Object FullName)
if (!$fragments.Count) {
    throw "No Clang compilation database fragments found in $root. Build with /p:ClangDB=true."
}

$entries = @(foreach ($fragment in $fragments) {
    # clang writes comma-terminated objects, including when a command emits a PCH.
    $content = (Get-Content -LiteralPath $fragment.FullName -Raw -Encoding UTF8).Trim().TrimEnd(',')
    if (!$content) { throw "Empty compilation database fragment: $($fragment.FullName)" }
    foreach ($entry in (ConvertFrom-Json -InputObject "[$content]")) {
        if (!$entry.directory -or !$entry.file -or !$entry.arguments.Count) {
            throw "Invalid compilation database entry in $($fragment.FullName)"
        }
        $entry.arguments = @(for ($i = 0; $i -lt $entry.arguments.Count; $i++) {
            $argument = $entry.arguments[$i]
            if ($argument -ceq '-MJ' -or $argument -ceq '-clang:-MJ') {
                $i++
            } elseif (!$argument.StartsWith('-MJ') -and !$argument.StartsWith('-clang:-MJ')) {
                $argument
            }
        })
        $entry
    }
})

$destination = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputPath)
$temporary = "$destination.$([Guid]::NewGuid().ToString('N')).tmp"
try {
    $json = ConvertTo-Json -InputObject $entries -Depth 8
    [IO.File]::WriteAllText($temporary, $json)
    Move-Item -LiteralPath $temporary -Destination $destination -Force
} finally {
    if (Test-Path -LiteralPath $temporary) { Remove-Item -LiteralPath $temporary }
}
"Wrote $($entries.Count) compile commands to $destination"
