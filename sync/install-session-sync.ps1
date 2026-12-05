# Install the session start sync on this PC (safe to run again).
# Copies session-sync.ps1 to ~\.claude\hooks and registers it as a SessionStart hook
# in .claude\settings.local.json of this repository (per PC, not committed).
$ErrorActionPreference = 'Stop'
$repo = Split-Path $PSScriptRoot -Parent

$hooks = Join-Path $HOME '.claude\hooks'
New-Item -ItemType Directory -Force $hooks | Out-Null
$installed = Join-Path $hooks 'mame-session-sync.ps1'
Copy-Item (Join-Path $PSScriptRoot 'session-sync.ps1') $installed -Force

$settingsDir = Join-Path $repo '.claude'
New-Item -ItemType Directory -Force $settingsDir | Out-Null
$settingsFile = Join-Path $settingsDir 'settings.local.json'
$settings = $null
if (Test-Path $settingsFile) { $settings = Get-Content $settingsFile -Raw -Encoding UTF8 | ConvertFrom-Json }
if ($null -eq $settings) { $settings = New-Object psobject }
if ($null -eq $settings.hooks) { $settings | Add-Member -NotePropertyName hooks -NotePropertyValue (New-Object psobject) -Force }

$command = 'powershell -NoProfile -ExecutionPolicy Bypass -File "{0}" -Repo "{1}"' -f
    $installed.Replace('\', '/'), $repo.Replace('\', '/')
$entry = [pscustomobject]@{
    matcher = 'startup|resume|clear'
    hooks   = @([pscustomobject]@{ type = 'command'; command = $command; timeout = 90 })
}
$others = @($settings.hooks.SessionStart | Where-Object { $_ -and ($_.hooks.command -notmatch 'mame-session-sync') })
$settings.hooks | Add-Member -NotePropertyName SessionStart -NotePropertyValue @($others + $entry) -Force

$json = $settings | ConvertTo-Json -Depth 20
[IO.File]::WriteAllText($settingsFile, $json, (New-Object Text.UTF8Encoding $false))
Write-Host "Allineamento all'avvio installato: $installed"
