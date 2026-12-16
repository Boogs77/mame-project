# Claude Code SessionStart hook: bring this PC up to date and report what is left to do.
# It only pulls (fast-forward). It never commits, pushes or runs scripts from the repository.
# The hook runs a copy installed by install-session-sync.ps1, so a change pulled from
# GitHub does not run by itself at the next start.
param([Parameter(Mandatory = $true)][string]$Repo)

$ErrorActionPreference = 'Continue'
$env:GIT_TERMINAL_PROMPT = '0'

# Fetch + merge instead of pull: other startup hooks pull the same repositories in parallel,
# and two writers of FETCH_HEAD make pull fail with "Cannot fast-forward to multiple branches".
function Update-Repo($path) {
    $out = git -C $path fetch --quiet --no-write-fetch-head 2>&1
    if ($LASTEXITCODE -ne 0) { return $out }
    git -C $path merge --ff-only --quiet '@{u}' 2>&1
}

function Sync-Repo($path) {
    $name = Split-Path $path -Leaf
    if (-not (Test-Path (Join-Path $path '.git'))) { "- ${name}: non presente su questo PC."; return }
    $before = git -C $path rev-parse --short HEAD
    $output = Update-Repo $path
    if ($LASTEXITCODE -ne 0) {
        # Another startup hook may be pulling the same repository: try once more.
        Start-Sleep -Seconds 3
        $output = Update-Repo $path
    }
    $failed = $LASTEXITCODE -ne 0
    $after = git -C $path rev-parse --short HEAD
    $ahead = git -C $path rev-list --count '@{u}..HEAD'
    $behind = git -C $path rev-list --count 'HEAD..@{u}'
    $changed = @(git -C $path status --porcelain).Count
    if ($failed) { "- ${name}: PULL NON RIUSCITO, avvisare Marco prima di modificare: $($output -join ' ')" }
    elseif ($before -ne $after) { "- ${name}: aggiornato da $before a $after." }
    else { "- ${name}: nessun commit nuovo ($after)." }
    if ($behind -gt 0) { "  Indietro di $behind commit rispetto a GitHub." }
    if ($ahead -gt 0) { "  $ahead commit non ancora inviati: proporre a Marco il push." }
    if ($changed -gt 0) { "  $changed file modificati o nuovi non committati: dirlo a Marco e proporre commit e push." }
}

'[allineamento PC] Eseguito all''avvio della sessione:'
Sync-Repo $Repo
Sync-Repo (Join-Path (Split-Path $Repo -Parent) 'Classic Arcade')
Sync-Repo (Join-Path (Split-Path $Repo -Parent) 'Scuola')

# Scrapstorm V mirrors the horizontal Scrapstorm by Stefano (stefanopattaro/scrapstorm-arcade).
# This only reports: porting the new commits to godot-games\scrapstorm-verticale is done by Claude
# in the session, then MIRRORED_COMMIT is updated. The clone sits next to this repository and is
# only pulled (fast-forward), never edited.
$up = Join-Path (Split-Path $Repo -Parent) 'scrapstorm-arcade'
$mirrorFile = Join-Path $Repo 'godot-games\scrapstorm-verticale\MIRRORED_COMMIT'
if (Test-Path $mirrorFile) {
    if (-not (Test-Path (Join-Path $up '.git'))) {
        '- Scrapstorm V: manca il clone di Stefano (scrapstorm-arcade accanto a questo repository): clonarlo da GitHub per controllare le novita''.'
    } else {
        Update-Repo $up | Out-Null
        $mirrored = (Get-Content $mirrorFile -Raw).Trim()
        $new = @(git -C $up log --oneline "$mirrored..HEAD" 2>$null)
        if ($new.Count -gt 0) {
            "- Scrapstorm V: Stefano ha $($new.Count) commit nuovi nell'orizzontale dall'ultimo riportato ($($mirrored.Substring(0,7))). Riportare le modifiche nel verticale (godot-games/scrapstorm-verticale/game, 240x320), aggiornare MIRRORED_COMMIT e proporre commit a Marco:"
            $new | ForEach-Object { "    $_" }
        } else {
            '- Scrapstorm V: allineato con l''orizzontale di Stefano.'
        }
    }
}

$tools = [ordered]@{
    'MAME'    = 'mame\mame0289b_x64\mame.exe'
    'SGDK'    = 'tools\sgdk\makefile.gen'
    'Java'    = 'tools\jre'
    'Godot'   = 'tools\godot\Godot_v4.7.2-stable_win64.exe'
}
$missing = @($tools.Keys | Where-Object { -not (Test-Path (Join-Path $Repo $tools[$_])) })
if (Get-Command py -ErrorAction SilentlyContinue) {
    py -c 'import PIL, numpy' 2>$null
    if ($LASTEXITCODE -ne 0) { $missing += 'Pillow/NumPy' }
} else {
    $missing += 'Python'
}
if ($missing.Count -gt 0) { "- Mancano: $($missing -join ', '). Eseguire allinea-pc.ps1 e riferire l'esito." }

$source = Join-Path $Repo 'sync\session-sync.ps1'
if ((Test-Path $source) -and (Get-FileHash $source).Hash -ne (Get-FileHash $PSCommandPath).Hash) {
    '- Lo script di allineamento nel repository e'' cambiato: mostrare le differenze a Marco e, se approva, eseguire sync\install-session-sync.ps1.'
}
exit 0
