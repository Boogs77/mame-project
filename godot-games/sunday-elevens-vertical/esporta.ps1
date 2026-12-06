# Export the Linux build and gather everything the cabinet needs in export\cabinato\ (not committed).
$ErrorActionPreference = 'Stop'
$game = $PSScriptRoot
$godot = Join-Path $game '..\..\tools\godot\Godot_v4.7.2-stable_win64_console.exe'
$out = Join-Path $game 'export\cabinato'
New-Item -ItemType Directory -Force (Join-Path $out 'snap'), (Join-Path $game 'export\linux') | Out-Null
New-Item -ItemType File -Force (Join-Path $game 'export\.gdignore') | Out-Null

& $godot --headless --path $game --import
if ($LASTEXITCODE) { throw 'Import failed.' }
& $godot --headless --path $game --export-release Linux
if ($LASTEXITCODE) { throw 'Export failed.' }

Copy-Item (Join-Path $game 'export\linux\sundayelevens-v.x86_64') $out -Force
Copy-Item (Join-Path $game 'cabinato\*.sh') $out -Force
Copy-Item (Join-Path $game 'cabinato\snap\sundayelevens-v.png') (Join-Path $out 'snap') -Force
Write-Host "Cabinet files ready in $out"
