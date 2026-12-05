# Allinea questo PC al repository: pull, strumenti, librerie Python e script dei giochi.
# Si puo' rilanciare senza danni. Commit e push avvengono solo dopo conferma.
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot

function Assert-Ok($what) {
    if ($LASTEXITCODE -ne 0) { throw "$what non riuscito: mi fermo. Copia il messaggio qui sopra e passalo a Claude." }
}

Write-Host "`n== 1. Aggiornamento da GitHub"
git pull --ff-only
Assert-Ok 'git pull (mame-project)'
$classic = Join-Path (Split-Path $PSScriptRoot -Parent) 'Classic Arcade'
if (Test-Path (Join-Path $classic '.git')) {
    git -C $classic pull --ff-only
    Assert-Ok 'git pull (Classic Arcade)'
} else {
    Write-Host "Classic Arcade non trovato in $classic : saltato."
}

Write-Host "`n== Allineamento automatico all'avvio di Claude"
& powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'sync\install-session-sync.ps1')
Assert-Ok 'install-session-sync.ps1'

Write-Host "`n== 2. MAME, SGDK, Java e Godot (scarica solo quello che manca)"
foreach ($script in 'setup-mame.ps1', 'setup-sgdk.ps1', 'setup-godot.ps1') {
    powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot $script)
    Assert-Ok $script
}

Write-Host "`n== 3. Librerie Python"
py -m pip install --user --quiet pillow numpy
Assert-Ok 'pip install'

Write-Host "`n== 4. Script dei giochi non ancora su GitHub"
$new = @(git ls-files --others --exclude-standard -- 'games/*/tools/*')
Assert-Ok 'git ls-files'
if ($new.Count -eq 0) {
    Write-Host "Nessuno script nuovo da caricare."
} else {
    $new | ForEach-Object { Write-Host "  $_" }
    $answer = Read-Host "Faccio commit e push di questi $($new.Count) file? (s/N)"
    if ($answer -eq 's') {
        git add -- 'games/*/tools/*'
        Assert-Ok 'git add'
        git commit -m 'Track per-game tool scripts' -- 'games/*/tools/*'
        Assert-Ok 'git commit'
        git push
        Assert-Ok 'git push'
    } else {
        Write-Host "Non caricati."
    }
}

Write-Host "`n== Stato finale (altre modifiche locali restano come sono)"
git status --short --branch
$backup = Join-Path $HOME 'Documents\CLAUDE-mame-project.backup.md'
if (Test-Path $backup) { Write-Host "C'e' una copia del vecchio CLAUDE.md in $backup : confrontala con quello nuovo." }
