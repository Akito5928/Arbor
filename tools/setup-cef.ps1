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

if (-not $archiveName -or -not $url) {
    throw 'config/cef-version.txt is invalid.'
}

$requiredFiles = @(
    (Join-Path $cefRoot 'include/cef_app.h'),
    (Join-Path $cefRoot 'Release/bootstrap.exe')
)
if (($requiredFiles | Where-Object { -not (Test-Path $_) }).Count -eq 0) {
    Write-Host "CEF is already present: $cefRoot"
    exit 0
}
if (Test-Path $cefRoot) {
    throw "An incomplete CEF directory exists at '$cefRoot'. Remove it and rerun setup."
}

New-Item -ItemType Directory -Force -Path $downloads | Out-Null
$archive = Join-Path $downloads $archiveName
if (-not (Test-Path $archive)) {
    Write-Host 'Downloading the pinned CEF Standard Binary Distribution (approximately 350 MB)...'
    Write-Host 'The archive is stored only inside this Arbor repository.'
    & curl.exe --fail --location --retry 3 --output $archive $url
    if ($LASTEXITCODE -ne 0) {
        throw "CEF download failed with exit code $LASTEXITCODE"
    }
}

$extract = Join-Path $thirdParty 'cef-extract'
if (Test-Path $extract) {
    Remove-Item -Recurse -Force $extract
}
New-Item -ItemType Directory -Force -Path $extract | Out-Null

# GitHub's Windows images include 7-Zip. Its native bzip2 + tar handling is
# substantially faster than the inbox bsdtar for the CEF SDK's many files.
$sevenZip = Get-Command 7z.exe -ErrorAction SilentlyContinue
if (-not $sevenZip) {
    $knownPath = Join-Path $env:ProgramFiles '7-Zip/7z.exe'
    if (Test-Path $knownPath) {
        $sevenZip = [pscustomobject]@{ Source = $knownPath }
    }
}

if ($sevenZip) {
    Write-Host "Extracting CEF with 7-Zip: $($sevenZip.Source)"
    & $sevenZip.Source x $archive "-o$extract" -y -bso1 -bsp1
    if ($LASTEXITCODE -ne 0) {
        throw "CEF bzip2 extraction failed with exit code $LASTEXITCODE"
    }

    $tarArchive = Get-ChildItem -Path $extract -Filter '*.tar' -File | Select-Object -First 1
    if (-not $tarArchive) {
        throw 'The CEF .tar.bz2 archive did not produce the expected .tar file.'
    }

    & $sevenZip.Source x $tarArchive.FullName "-o$extract" -y -bso1 -bsp1
    if ($LASTEXITCODE -ne 0) {
        throw "CEF tar extraction failed with exit code $LASTEXITCODE"
    }
    Remove-Item -Force $tarArchive.FullName
}
else {
    Write-Warning '7-Zip was not found; falling back to the slower Windows tar.exe extractor.'
    & tar.exe -xjf $archive -C $extract
    if ($LASTEXITCODE -ne 0) {
        throw "CEF extraction failed with exit code $LASTEXITCODE"
    }
}

$cefDir = Get-ChildItem -Directory $extract |
    Where-Object { Test-Path (Join-Path $_.FullName 'include/cef_app.h') } |
    Select-Object -First 1
if (-not $cefDir) {
    throw 'The downloaded archive did not contain the expected CEF SDK layout.'
}

Move-Item -Path $cefDir.FullName -Destination $cefRoot
Remove-Item -Recurse -Force $extract

foreach ($requiredFile in $requiredFiles) {
    if (-not (Test-Path $requiredFile)) {
        throw "The extracted CEF SDK is missing required file: $requiredFile"
    }
}

if (-not $KeepArchive) {
    Remove-Item -Force $archive
}
Write-Host "CEF is ready: $cefRoot"
Write-Host 'No system-wide package, registry setting, or installer was used.'
