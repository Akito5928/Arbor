[CmdletBinding()]
param([switch]$KeepArchive)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$thirdParty = Join-Path $root 'third_party'
$cefRoot = Join-Path $thirdParty 'cef'
$downloads = Join-Path $thirdParty 'downloads'
$cefConfig = Get-Content -Raw (Join-Path $root 'config/cef-version.txt')
$archiveName = ([regex]::Match($cefConfig, '(?m)^CEF_ARCHIVE=(.+)$')).Groups[1].Value.Trim()
$url = ([regex]::Match($cefConfig, '(?m)^CEF_URL=(.+)$')).Groups[1].Value.Trim()
if (-not $archiveName -or -not $url) { throw 'config/cef-version.txt is invalid.' }
if (Test-Path (Join-Path $cefRoot 'include/cef_app.h')) {
    if (-not (Test-Path (Join-Path $cefRoot 'Release/bootstrap.exe'))) { throw 'CEF headers are present but the required Release sandbox bootstrap.exe is missing. Remove third_party/cef and rerun setup with the bootstrap-enabled distribution.' }
    Write-Host "CEF is already present: $cefRoot"
    exit 0
}
New-Item -ItemType Directory -Force -Path $downloads | Out-Null
$archive = Join-Path $downloads $archiveName
if (-not (Test-Path $archive)) {
    Write-Host 'Downloading the pinned CEF Standard Binary Distribution (approximately 350 MB)...'
    Write-Host 'The archive is stored only inside this Arbor repository.'
    & curl.exe --fail --location --retry 3 --output $archive $url
    if ($LASTEXITCODE -ne 0) { throw "CEF download failed with exit code $LASTEXITCODE" }
}
$extract = Join-Path $thirdParty 'cef-extract'
if (Test-Path $extract) { Remove-Item -Recurse -Force $extract }
New-Item -ItemType Directory -Force -Path $extract | Out-Null
Write-Host 'Extracting CEF into the project-local third_party folder...'
& tar.exe -xjf $archive -C $extract
if ($LASTEXITCODE -ne 0) { throw "CEF extraction failed with exit code $LASTEXITCODE" }
$cefDir = Get-ChildItem -Directory $extract | Where-Object { Test-Path (Join-Path $_.FullName 'include/cef_app.h') } | Select-Object -First 1
if (-not $cefDir) { throw 'The downloaded archive did not contain the expected CEF SDK layout.' }
if (Test-Path $cefRoot) { Remove-Item -Recurse -Force $cefRoot }
Move-Item -Path $cefDir.FullName -Destination $cefRoot
Remove-Item -Recurse -Force $extract
if (-not (Test-Path (Join-Path $cefRoot 'Release/bootstrap.exe'))) { throw 'This CEF archive does not include the required Release sandbox bootstrap.exe. Arbor will not silently disable the Chromium sandbox.' }
if (-not $KeepArchive) { Remove-Item -Force $archive }
Write-Host "CEF is ready: $cefRoot"
Write-Host 'No system-wide package, registry setting, or installer was used.'
