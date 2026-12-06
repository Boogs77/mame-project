# Tin Sparrows V (vertical)

Vertical-screen version of [Tin Sparrows](../tin-sparrows/) for the vertical cabinet. Same game, same rules and missions; the picture stands upright on a 224x320 screen. **MAME must run it with `-rol`** (`play.cmd` does). On a vertical monitor MAME already rotates games with `rol 1` in `mame.ini`.

![Tin Sparrows V screenshot](../../frontend/artwork/snap/tinsparrowsv.png)

How: the game still runs in Mega Drive space (320x224). `tools/make_assets.py` rotates art and maps by 90 degrees; `src/main.c` rotates the pad (screen up = hardware east), uses a rotated font and swaps the few places where up and down matter (hut spawn point, grenade arc, sprite sorting, HUD). Text is laid out on 28 columns x 40 rows. Keep it in step with the horizontal game: a change to `games/tin-sparrows` is made here too.

An original top-down squad shooter for the Sega Mega Drive. Lead three soldiers in tin helmets, blow up every hut and leave no foe standing. It borrows the general idea of the squad shooter genre; name, characters, graphics, sounds, maps and code are original.

## Play

The ready-made ROM is [release/tinsparrows-v.bin](release/tinsparrows-v.bin). On Windows double-click `play.cmd`, or run:

```
mame genesis -rol -cart <full path to>/release/tinsparrows-v.bin
```

| Action | Pad | MAME default key |
|---|---|---|
| Move | D-pad | Arrow keys |
| Fire (hold) | A | Left Ctrl |
| Grenade | B | Left Alt |
| Hold aim (walk while firing the same way) | C | Space |
| Start / pause | Start | 1 |

## Duel (two players)

Press Start on pad 2 at the title screen: one soldier each on a single screen, same buttons. The first to 5 wins.

## Rules

- A yellow arrow points to the nearest hut, then to the nearest foe.
- 3 missions. Win by destroying all huts and defeating all foes.
- One hit takes down a soldier; the next one in line takes the lead.
- Huts fall only to grenades and keep sending out foes until destroyed. Grenades hurt your own squad too.
- Crates give 4 grenades. If you run out with huts still standing, a crate comes back.
- Water slows the squad.
- 3 tries per game.

## Build

```
sh build.sh
```

Needs the tools described in the [main README](../../README.md). The script regenerates art and maps from `tools/make_assets.py`, builds `out/rom.bin` and copies it to `release/tinsparrows-v.bin`.

## Status

Tested in MAME 0.289 on Windows with scripted input: start, movement, firing, destroying a hut, mission change, losing all tries. The mission change test set the win condition directly in memory.

Not tested: a full game played by hand, difficulty balance, sound, the cabinet.

## Test

    mame genesis -rol -cart out/rom.bin -autoboot_script tools/test_vertical.lua

Writes screenshots (title, briefing, walking screen-up, firing right, grenade) to the snapshot folder. Not played by hand yet.
