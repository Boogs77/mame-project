# Download the Mega Drive build tools: SGDK 2.11 into tools\sgdk and a Java 21 runtime into tools\jre.
# Run: powershell -ExecutionPolicy Bypass -File setup-sgdk.ps1
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

$tools = Join-Path $PSScriptRoot 'tools'
$download = Join-Path $tools 'download'
New-Item -ItemType Directory -Force $download | Out-Null

function Get-File($url, $name) {
    $file = Join-Path $download $name
    Write-Host "Downloading $name"
    Invoke-WebRequest $url -OutFile $file -UseBasicParsing
    $file
}

$sgdk = Join-Path $tools 'sgdk'
if (-not (Test-Path (Join-Path $sgdk 'makefile.gen'))) {
    $file = Get-File 'https://github.com/Stephane-D/SGDK/releases/download/v2.11/sgdk211.7z' 'sgdk211.7z'
    $unpack = Join-Path $download 'sgdk'
    New-Item -ItemType Directory -Force $unpack | Out-Null
    & "$env:SystemRoot\System32\tar.exe" -xf $file -C $unpack
    if ($LASTEXITCODE -ne 0) { throw 'SGDK extraction failed.' }
    $found = Get-ChildItem $unpack -Recurse -Filter makefile.gen | Select-Object -First 1
    Move-Item $found.DirectoryName $sgdk
}

$jre = Join-Path $tools 'jre'
if (-not (Test-Path $jre)) {
    $file = Get-File 'https://github.com/adoptium/temurin21-binaries/releases/download/jdk-21.0.13.1%2B2/OpenJDK21U-jre_x64_windows_hotspot_21.0.13.1_2.zip' 'jre.zip'
    if ((Get-FileHash $file -Algorithm SHA256).Hash -ne 'e15ee1e54a5a3b38027a09cedfa87bc3348d7dd3ce50866dd3d9671d7fffc6c1') {
        throw 'Java checksum mismatch.'
    }
    Expand-Archive $file $jre
}
Remove-Item $download -Recurse -Force
Write-Host "Done: $tools"
