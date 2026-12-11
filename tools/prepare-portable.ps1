[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$Root
)
$ErrorActionPreference = 'Stop'
$resolved = (Resolve-Path -LiteralPath $Root).Path
# These are build/test outputs, not runtime dependencies. Keep all CEF payloads,
# locales, resources, DLLs and the Arbor bootstrap/client untouched.
$patterns = @('*.lib','*.exp','*.pdb','*.ilk','*.obj')
$removedBytes = [int64]0
$removedCount = 0
foreach ($pattern in $patterns) {
    Get-ChildItem -LiteralPath $resolved -Filter $pattern -File -Recurse | ForEach-Object {
        $removedBytes += $_.Length
        $removedCount++
        Remove-Item -LiteralPath $_.FullName -Force
    }
}
$testExecutables = @('arbor_core_tests.exe','arbor_rendering_contract_tests.exe')
foreach ($name in $testExecutables) {
    $path = Join-Path $resolved $name
    if (Test-Path -LiteralPath $path) {
        $item = Get-Item -LiteralPath $path
        $removedBytes += $item.Length
        $removedCount++
        Remove-Item -LiteralPath $path -Force
    }
}
$remaining = Get-ChildItem -LiteralPath $resolved -File -Recurse
$remainingBytes = ($remaining | Measure-Object -Property Length -Sum).Sum
Write-Host ("Removed build-only files: {0} ({1:N2} MiB)" -f $removedCount,($removedBytes/1MB))
Write-Host ("Portable runtime files: {0}" -f $remaining.Count)
Write-Host ("Portable extracted size: {0:N2} MiB ({1} bytes)" -f ($remainingBytes/1MB),$remainingBytes)
