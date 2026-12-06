# Scrapstorm V (vertical)

Working copy of Scrapstorm 0.2 (`stefanopattaro/scrapstorm-arcade`, commit `0ed9eef`) for the vertical cabinet: logical screen **240x320**, project in [game/](game/). Plan and cabinet data: [SCHEDA-VERTICALE.md](SCHEDA-VERTICALE.md).

![Scrapstorm V screenshot](../../frontend/artwork/snap/scrapstormv.png)

## Rule: keep it in step with the horizontal game

Whenever the horizontal Scrapstorm changes (Stefano's repository, or the changes made together with Marco), the same change is made here, adapted to 240x320. Stefano's project itself is never edited from this repository. Layout constants live at the top of `world.gd` (`W`, `H`, `CX`, `DY`, `YMIN`, `YMAX`, `XMIN`, `XMAX`) and `hud.gd` (`L`, `R`, `BOT`, `CX`, `DY`). The last horizontal commit mirrored is in `MIRRORED_COMMIT`; the session start hook (`sync/session-sync.ps1`) reports new commits from Stefano's repository, and Claude ports them.

## State (6/12/2026)

- Done: gameplay, title, scores, demo, entry, continue and operator menu laid out for 240x320; the game runs in a SubViewport and is shown rotated (counter-clockwise by default, `--rot=cw` for the other way) in a 320x240 frame stretched 4x2 to 1280x480 (`game/scripts/rotator.gd`, `rotator.tscn` is the main scene). `cabinato/scrapstorm-v.sh` is the cabinet launcher (1280x480, no Project Monster mapping). Checked only with screenshots on the PC.
- Not done: Whirlwind mapping (one USB joystick for both players; needs its GUID, read on the cabinet; quit = Start 1 held + Start 2 = button 27), whether X takes the 1280x480i mode, rotation direction, safe margins (16/12 px are the "Mostro" values), cabinet tests.

## Try it on the PC

    tools/godot/Godot_v4.7.2-stable_win64.exe --path godot-games/scrapstorm-verticale/game --windowed -- --windowed

Options after `--` are the same as the horizontal game (`--state=play2`, `--shot=file.png --frames=300`, `--autoplay`, ...).

The window shows the game sideways, as the tube does before it is turned. Add `--windowed` after `--` too, or the game goes full screen and is stretched to the screen ratio.
