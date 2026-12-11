$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
if (-not (Test-Path (Join-Path $root 'third_party/cef/include/cef_app.h'))) {
    throw 'CEF SDK is missing. Run: .\tools\setup-cef.ps1'
}
if (-not (Test-Path (Join-Path $root 'third_party/cef/Release/bootstrap.exe'))) {
    throw 'CEF sandbox bootstrap is missing. Arbor will not build with the sandbox disabled.'
}
$cmakeCommand = Get-Command cmake -ErrorAction SilentlyContinue
$cmake = if ($cmakeCommand) { $cmakeCommand.Source } else { $null }
if (-not $cmake) {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path $vswhere) {
        $vsPath = & $vswhere -latest -products '*' -requires Microsoft.Component.MSBuild -property installationPath
        if ($vsPath) {
            $candidate = Join-Path $vsPath 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
            if (Test-Path $candidate) { $cmake = $candidate }
        }
    }
}
if (-not $cmake) { throw 'CMake was not found. Use the Visual Studio 2026 Developer PowerShell; no tools will be installed automatically.' }
& $cmake --preset windows-x64-release
if ($LASTEXITCODE -ne 0) { throw 'CMake configure failed.' }
& $cmake --build --preset windows-release --parallel
if ($LASTEXITCODE -ne 0) { throw 'Arbor build failed.' }
Write-Host 'Build output: out/build/windows-x64-release/Release (Arbor.exe + Arbor.dll + CEF runtime)'
