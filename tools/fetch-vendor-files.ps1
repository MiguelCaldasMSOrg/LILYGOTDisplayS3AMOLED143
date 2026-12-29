# Downloads the third-party files that are not committed because their terms do not allow redistribution.
# Run from anywhere: powershell -ExecutionPolicy Bypass -File tools\fetch-vendor-files.ps1
[CmdletBinding()]
param(
  [switch]$Force
)

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12

$root = Split-Path -Parent $PSScriptRoot
$files = Get-Content -Raw -Encoding UTF8 -LiteralPath (Join-Path $PSScriptRoot 'vendor-local-files.json') | ConvertFrom-Json
$failed = @()

foreach ($file in $files) {
  $target = Join-Path $root ($file.path -replace '/', '\')
  if ((Test-Path -LiteralPath $target) -and -not $Force) {
    if ((Get-FileHash -Algorithm SHA256 -LiteralPath $target).Hash -eq $file.sha256) {
      Write-Output "present    $($file.path)"
    } else {
      Write-Warning "$($file.path) differs from the recorded file; use -Force to replace it"
    }
    continue
  }
  New-Item -ItemType Directory -Force -Path (Split-Path -Parent $target) | Out-Null
  try {
    Invoke-WebRequest -UseBasicParsing -Uri $file.url -OutFile $target -UserAgent 'Mozilla/5.0'
  } catch {
    Write-Warning "$($file.path): $($_.Exception.Message)"
    $failed += $file.path
    continue
  }
  if ((Get-FileHash -Algorithm SHA256 -LiteralPath $target).Hash -eq $file.sha256) {
    Write-Output "downloaded $($file.path)"
  } else {
    Write-Warning "$($file.path): the publisher now serves a different file than the recorded one"
  }
}

if ($failed.Count -gt 0) {
  Write-Error "$($failed.Count) file(s) could not be downloaded"
}
