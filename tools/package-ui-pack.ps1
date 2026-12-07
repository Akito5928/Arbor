[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$SourceDirectory,
    [Parameter(Mandatory=$true)][string]$OutputFile
)
$ErrorActionPreference = 'Stop'
$source = (Resolve-Path $SourceDirectory).Path
$manifestPath = Join-Path $source 'manifest.json'
if (-not (Test-Path $manifestPath)) { throw 'manifest.json is required at the package root.' }
$manifest = Get-Content -Raw -Encoding UTF8 $manifestPath | ConvertFrom-Json
foreach ($field in @('id','name','version','arborVersion','uiApiVersion','entry','permissions')) {
    if ($null -eq $manifest.$field) { throw "manifest.json is missing '$field'." }
}
if ($manifest.arborVersion -ne '1.0.0' -or $manifest.uiApiVersion -ne '1.0') {
    throw 'This package template targets Arbor 1.0.0 and UI API 1.0.'
}
$entry = Join-Path $source $manifest.entry
if (-not (Test-Path $entry -PathType Leaf)) { throw "Entry file does not exist: $($manifest.entry)" }
$out = [System.IO.Path]::GetFullPath($OutputFile)
$outDir = Split-Path -Parent $out
New-Item -ItemType Directory -Force -Path $outDir | Out-Null
if (Test-Path $out) { Remove-Item -Force $out }
$temp = Join-Path $outDir ([System.IO.Path]::GetRandomFileName())
New-Item -ItemType Directory -Path $temp | Out-Null
try {
    Get-ChildItem -LiteralPath $source -Force | Copy-Item -Destination $temp -Recurse -Force
    Compress-Archive -Path (Join-Path $temp '*') -DestinationPath $out -CompressionLevel Optimal
} finally {
    Remove-Item -LiteralPath $temp -Recurse -Force -ErrorAction SilentlyContinue
}
Write-Host "Created Arbor UI Pack: $out"
