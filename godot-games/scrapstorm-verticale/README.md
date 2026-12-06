# Scrapstorm V (vertical)

Working copy of Scrapstorm 0.2 (`stefanopattaro/scrapstorm-arcade`, commit `0ed9eef`) for the vertical cabinet: logical screen **240x320**, project in [game/](game/). Plan and cabinet data: [SCHEDA-VERTICALE.md](SCHEDA-VERTICALE.md).

## Rule: keep it in step with the horizontal game

Whenever the horizontal Scrapstorm changes (Stefano's repository, or the changes made together with Marco), the same change is made here, adapted to 240x320. Stefano's project itself is never edited from this repository. Layout constants live at the top of `world.gd` (`W`, `H`, `CX`, `DY`, `YMIN`, `YMAX`, `XMIN`, `XMAX`) and `hud.gd` (`L`, `R`, `BOT`, `CX`, `DY`). Last horizontal commit mirrored: `0ed9eef`.

## State (6/12/2026)

- Done: gameplay, title, scores, demo, entry, continue and operator menu laid out for 240x320; checked only with screenshots on the PC.
- Not done: rotation and 4x2 scale for the 1280x480 CRT (SCHEDA 3.1), Whirlwind joystick mapping, `scrapstorm.sh` for the vertical cabinet, safe margins (16/12 px are the "Mostro" values), cabinet tests.

## Try it on the PC

    tools/godot/Godot_v4.7.2-stable_win64.exe --path godot-games/scrapstorm-verticale/game --windowed

Options after `--` are the same as the horizontal game (`--state=play2`, `--shot=file.png --frames=300`, `--autoplay`, ...).
