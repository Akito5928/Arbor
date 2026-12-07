$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
Set-Location $Root
cmake --preset host-tests
cmake --build --preset host-tests
ctest --preset host-tests
