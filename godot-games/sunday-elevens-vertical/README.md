# Sunday Elevens V (vertical) - Godot version for the vertical cabinet

Vertical-screen copy of [Sunday Elevens](../sunday-elevens/README.md) (the eleven-a-side football game, genre of Sensible Soccer). Same game and rules. The pitch stands upright on a 240x320 screen with the goals at the top and bottom, as in that genre; the horizontal version shows the same pitch on a landscape 320x240 screen.

![Sunday Elevens V screenshot](../../frontend/artwork/snap/sundayelevensv.png)

**Method (same as [Scrapstorm V](../scrapstorm-verticale/README.md)):** the game (`main.tscn`) draws upright in a 240x320 SubViewport; `rotator.gd` shows it rotated by 90 degrees in a 320x240 frame that the project stretches 4x2 to 1280x480 (the vertical CRT, 15 kHz, tube on its side). Controls are not rotated: up is up. The game logic is unchanged; only `VIEW` and the title/HUD layout in `main.gd` differ. Options after `--`: `--windowed` (as before), `--rot=cw|ccw` (default ccw, to be confirmed on the cabinet), `--rotshot=file.png --frames=N`.

**Keep it in step with the horizontal game:** every change to `godot-games/sunday-elevens` is made here too.

**Not done / not tried:** the Whirlwind mapping (one USB joystick for both players, see `scrapstorm-verticale/SCHEDA-VERTICALE.md`), the cabinet launcher (`cabinato/sundayelevens-v.sh`: resolution set to 1280x480, still has the Project Monster mapping of the Mostro, to replace), safe margins, any test on the cabinet. Checked only with screenshots of the title and of a demonstration match on the PC.

The rest of this file is the README of the horizontal game and describes the horizontal version.

# Sunday Elevens - Godot version for the cabinet

An original top-down football game in the genre of Sensible Soccer: eleven a side, small players, a lot of pitch on screen, one button. It grew from [the Mega Drive Sunday Sevens](../../games/sunday-sevens/README.md) and runs natively on the cabinet in Godot 4.7 (not in MAME). Art is drawn by `tools/make_art.py`. Technical choices are those of Stefano's [Scrapstorm](https://github.com/stefanopattaro/scrapstorm-arcade), already running there:

| | |
|---|---|
| Video | 320x240, integer scale to 640x480, 60 Hz, 31 kHz CRT, no mode change |
| Renderer | `gl_compatibility` |
| Safe margins | 16 px at the sides, 12 px top and bottom |
| Controls | MAME default keys, or two joysticks; coins; free play |
| Distribution | one Linux executable with a `.sh` launcher, listed by the Attract-Mode emulator `Giochi-Sala` |
| Audio | ALSA, sounds synthesised at start |

## Play on the PC

Double-click `play.cmd` (Godot is installed by `setup-godot.ps1`).

| | Player 1 | Player 2 | Cabinet |
|---|---|---|---|
| Run | Arrow keys | R F D G | joystick |
| Button | Ctrl | A | button 1 |
| Start / pause | 1 | 2 | START |
| Coin | 5 | 6 | COIN |
| Exit | Esc | | the two exit buttons together |

The one button: tap to pass, hold to shoot, press for a high ball to head it, press away from the ball to slide. Throw-ins are taken by hand: turn with the joystick, tap for the nearest team mate that way or hold for a longer throw. Just after a kick the joystick still steers the ball: sideways curls it, pulled back lifts it, pushed on keeps it low.

One credit for each player: START 1 plays against the computer, START 2 starts a two-player match with two credits. Left / right on the title screen choose the team. After 15 seconds without credits the computer plays a silent demonstration.

## Install on the cabinet

1. On the PC: `powershell -ExecutionPolicy Bypass -File esporta.ps1`.
2. Copy the folder `export/cabinato/` to the cabinet.
3. There, inside the folder: `sh installa.sh` (copies to `~/giochi-sala`).
4. Try it: `~/giochi-sala/sundayelevens.sh --print-fps -- --input-log --safe-area`.
5. In Attract-Mode: Configure > Emulators > Giochi-Sala > Generate Collection/Rom List. The emulator file is the one installed for Scrapstorm.

## Settings and diagnostics

`~/.local/share/sundayelevens/settings.cfg` (Windows: `%APPDATA%\sundayelevens\`), created at the first start:

| Entry | Default | Meaning |
|---|---|---|
| `free_play` | false | play without coins |
| `coins_per_credit` | 1 | coins for one credit |
| `demo_sound` | false | sound during the demonstration |
| `fullscreen` | true | full screen |

At start the game prints lines marked `[sundayelevens]` (GPU, renderer, screen, audio, joypads, settings). Options after `--`: `--input-log`, `--safe-area`, `--windowed`.

## Status

Tested on the Windows PC: screenshots (`tools/shots.gd`), coins and start with key events, a whole match played by the computer in headless mode. **Not tried on the cabinet**, nor by hand, nor with joysticks; 22 players have not been timed on the cabinet's PC. There is no operator menu and no high score table.

Missing for the genre: fouls, cards, penalties, aimed set pieces, replays, scorers, team tactics.
