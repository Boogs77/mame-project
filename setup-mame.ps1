# Download MAME 0.289 (official Windows x64 build) into mame\ next to this script.
# Run: powershell -ExecutionPolicy Bypass -File setup-mame.ps1
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'

$name = 'mame0289b_x64'
$url = "https://github.com/mamedev/mame/releases/download/mame0289/$name.exe"
$sha256 = 'a1aa7912168c9d1b05e611906bc21b8b9be3935822aead36d12a1da363150b7d'

$root = Join-Path $PSScriptRoot 'mame'
$target = Join-Path $root $name
if (Test-Path (Join-Path $target 'mame.exe')) { Write-Host "Already installed: $target"; exit 0 }

$download = Join-Path $root 'download'
New-Item -ItemType Directory -Force $download | Out-Null
$archive = Join-Path $download "$name.exe"
Write-Host "Downloading $url"
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
Invoke-WebRequest $url -OutFile $archive -UseBasicParsing

if ((Get-FileHash $archive -Algorithm SHA256).Hash -ne $sha256) {
    Remove-Item $archive
    throw 'Checksum mismatch: download removed.'
}

Write-Host "Extracting to $target"
# The official download is a self-extracting 7-Zip archive.
$run = Start-Process $archive -ArgumentList "-o`"$target`"", '-y' -Wait -PassThru
if ($run.ExitCode -ne 0 -or -not (Test-Path (Join-Path $target 'mame.exe'))) { throw 'Extraction failed.' }
Remove-Item $download -Recurse
Write-Host "Done: $target"
