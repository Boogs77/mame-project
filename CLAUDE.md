# MAME Project: rules for Claude and notes

Talk to Marco in Italian. Code, commits and READMEs in English.
Game descriptions and tool setup: [README.md](README.md).

## Working on two PCs

- Repository `Boogs77/mame-project` (private for now, to be made public), branch `main`.
- When Claude starts, the project hook runs `sync/session-sync.ps1` (installed copy in
  `~/.claude/hooks/`): it pulls this repository and Classic Arcade, then lists missing tools and
  work that is not committed or not pushed. It does not commit, push or install anything.
  Install it on each PC with `allinea-pc.cmd` (or `sync/install-session-sync.ps1`).
- If the `[allineamento PC]` message does not appear at startup, check `git status` and pull by hand.
- At the end of the work: commit and push, after Marco confirms.
- Never work on the same file on two PCs without syncing first.
- Claude's memories stay on a single PC: state and decisions are written in the private notes (imported below), not in this file.

### What does not come with git

- `tools/` in the main folder (SGDK 2.11, JRE 21, `asm6809`, Godot): prepare it on each PC.
  For Godot 4.7.2: `setup-godot.ps1`; projects in `godot-games/`, builds not committed.
  The scripts in `games/<game>/tools/`, on the other hand, are committed.
- MAME 0.289: on each PC run `setup-mame.ps1`, which installs it in `mame/` (excluded from git).
  Use only that copy (menu, `play.cmd`, automatic tests), never a MAME outside the project
  (Marco's request of 5/12). `allinea-pc.cmd` installs it if missing.
- Cabinet notes are in `../Classic Arcade/`, outside this repository.
- Copy of the cabinet package in `~/Documents/Mostro/Giochi nostri per il cabinato`.

### Aligning the other PC

- Double-click `allinea-pc.cmd` (or ask Claude to run `allinea-pc.ps1`): pull of this repository
  and of Classic Arcade, missing tools, Pillow and NumPy, then commit and push of the scripts in
  `games/<game>/tools/` only after confirmation.
- The scripts of the seven games that were missing on GitHub were uploaded on 5/12.

## Project rules

- Original arcade games (homebrew) for the Sega Mega Drive, to be played in MAME 0.289 and on the
  "Mostro" cabinet (GroovyArcade + GroovyMAME 0.289 + Attract-Mode Plus).
- Decision of 1/12/2026: Mega Drive with SGDK instead of Godot, because MAME does not run Godot games.
- No copies of existing games (name, characters, graphics, music, levels). Never use footage or
  frames of Prince of Persia or other games.
- Method in [docs/making-games.md](docs/making-games.md): follow it for new games or changes,
  starting from the movements. Before redoing many animations, show one in motion and get it
  approved.
- Build: `sh games/<game>/build.sh`. Close the game in MAME first (it locks `out/rom.bin`).
- The ready ROM (`games/<game>/release/`) is committed.
- Automatic tests: Lua scripts with `-autoboot_script` (keep the notifier reference), cfg/nvram/snap
  in a temporary folder. MAME machine: `genesis`.
- PC menu: `menu.pyw` (new game: add it to `GAMES`, with preview and marquee in
  `frontend/artwork/`). Cabinet package: `python frontend/make_cabinet.py`.

## Private notes

State, history and personal notes are kept in a private file next to this repository, synced with the cabinet notes. It is imported here when present:

@../Classic Arcade/mame-project-notes.md
- **A ogni avvio di sessione chiedi su quale PC ti trovi** (portatile di Marco `laptop-lenovo`, fisso di Marco `DESKTOP-VER`, PC di Stefano o altro), prima di installare hook, toccare la configurazione o scrivere il PC nel log. `hostname` serve a proporre la risposta, non a saltare la domanda.
- **Hook da installare dopo l'allineamento, senza chiedere**: a ogni avvio, dopo il pull e dopo la risposta su quale PC sei, confronta (fine riga esclusi) `mame-project/sync/session-sync.ps1` con `~/.claude/hooks/mame-session-sync.ps1` e `Classic Arcade/strumenti/cabinati/cabinati-giochi.ps1` con `~/.claude/hooks/cabinati-giochi.ps1`. Se una copia manca o è diversa, leggi le differenze e l'installer ed esegui l'installer (`mame-project/sync/install-session-sync.ps1`, `Classic Arcade/strumenti/cabinati/install-cabinati-hook.ps1`; per il secondo mantieni `-Alias` e `-AliasVerticale` già presenti nel `settings.local.json` di quel PC), poi di' cosa hai installato. Vale anche quando il messaggio dell'hook dice «se approva». Fermati e chiedi solo se il clone è divergente o se le differenze fanno qualcosa che non c'entra con l'allineamento (altri download o programmi, credenziali, cancellazioni).
