[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$Destination)

$ErrorActionPreference = 'Stop'
$uri = 'https://github.com/electron/rcedit/releases/download/v2.0.0/rcedit-x64.exe'
$directory = Split-Path -Parent $Destination
New-Item -ItemType Directory -Force -Path $directory | Out-Null
Invoke-WebRequest -Uri $uri -OutFile $Destination
if (-not (Test-Path $Destination) -or (Get-Item $Destination).Length -lt 100000) {
    throw 'The pinned rcedit download is missing or unexpectedly small.'
}
Write-Host "Downloaded pinned rcedit v2.0.0 to $Destination"
