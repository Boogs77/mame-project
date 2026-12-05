# Download Godot (official Windows x64 build) and its export templates into tools\godot\.
# The editor runs self-contained, so settings and templates stay in that folder.
# Run: powershell -ExecutionPolicy Bypass -File setup-godot.ps1
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
Add-Type -AssemblyName System.IO.Compression.FileSystem

$version = '4.7.2'
$base = "https://github.com/godotengine/godot/releases/download/$version-stable"
$editor = "Godot_v$version-stable_win64.exe.zip"
$templates = "Godot_v$version-stable_export_templates.tpz"
$hashes = @{
    $editor    = '731980f9608d61333e5baf54a2ef17210acc7a538446c0cb9969f002aca1e953'
    $templates = 'f298490b8d44d934be425a5a65a51bf15f422428b229a06a6e11d9ffea248011'
}

$root = Join-Path $PSScriptRoot 'tools\godot'
$download = Join-Path $root 'download'
$exe = Join-Path $root "Godot_v$version-stable_win64.exe"
$templateDir = Join-Path $root "editor_data\export_templates\$version.stable"
New-Item -ItemType Directory -Force $download, $templateDir | Out-Null
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

function Get-Verified($name) {
    $file = Join-Path $download $name
    Write-Host "Downloading $name"
    Invoke-WebRequest "$base/$name" -OutFile $file -UseBasicParsing
    if ((Get-FileHash $file -Algorithm SHA256).Hash -ne $hashes[$name]) {
        Remove-Item $file
        throw "Checksum mismatch: $name removed."
    }
    $file
}

if (-not (Test-Path $exe)) {
    [IO.Compression.ZipFile]::ExtractToDirectory((Get-Verified $editor), $root)
}
New-Item -ItemType File -Force (Join-Path $root '._sc_') | Out-Null

# Only the 64-bit PC templates (Windows and Linux) are kept.
if (-not (Test-Path (Join-Path $templateDir 'version.txt'))) {
    $zip = [IO.Compression.ZipFile]::OpenRead((Get-Verified $templates))
    try {
        foreach ($entry in $zip.Entries) {
            if ($entry.Name -match '^(version\.txt|(windows|linux)_(debug|release).*x86_64.*)$') {
                [IO.Compression.ZipFileExtensions]::ExtractToFile($entry, (Join-Path $templateDir $entry.Name), $true)
            }
        }
    } finally { $zip.Dispose() }
}
Remove-Item $download -Recurse
Write-Host "Done: $exe"
