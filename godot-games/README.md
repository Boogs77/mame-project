# Godot games

Games made with Godot 4.7 live here, one folder per game. They run natively on Windows and Linux, **not in MAME**; the Mega Drive games for MAME stay in `games/`.

## Games

- [sunday-elevens](sunday-elevens/) - eleven-a-side football, made for the cabinet; not yet tried there.
- [sunday-elevens-vertical](sunday-elevens-vertical/) - the same game for the vertical screen.
- [scrapstorm-verticale](scrapstorm-verticale/) - vertical working copy of Scrapstorm.
- [bomb-ballet](bomb-ballet/) - original vertical bomb-collecting platformer; playable: 30 stages, one or two players.

| | | |
|:--:|:--:|:--:|
| [![Sunday Elevens](../frontend/artwork/snap/sundayelevens.png)](sunday-elevens/)<br>Sunday Elevens | [![Sunday Elevens V](../frontend/artwork/snap/sundayelevensv.png)](sunday-elevens-vertical/)<br>Sunday Elevens V | [![Scrapstorm V](../frontend/artwork/snap/scrapstormv.png)](scrapstorm-verticale/)<br>Scrapstorm V |

## Setup (on each PC)

    powershell -ExecutionPolicy Bypass -File setup-godot.ps1

This puts the editor and the 64-bit Windows and Linux export templates in `tools/godot/`. Open the editor with `tools/godot/Godot_v4.7.2-stable_win64.exe`.

## Working from two PCs

- Commit the project sources, including `.import` and `export_presets.cfg` (check it holds no passwords).
- Do not commit `.godot/` or exported builds (`build/`, `export/`): a Windows build is over GitHub's 100 MB file limit. Export again on the PC that needs it.

## Cabinet

The target of the other arcade game for the cabinet, Scrapstorm, is 320x240 doubled to 640x480 at 60 Hz, with MAME's default keys. Use the same for new games. Nothing has been tried on the cabinet.
