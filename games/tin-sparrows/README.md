# Tin Sparrows

An original top-down squad shooter for the Sega Mega Drive. Lead three soldiers in tin helmets, blow up every hut and leave no foe standing. It borrows the general idea of the squad shooter genre; name, characters, graphics, sounds, maps and code are original.

![Tin Sparrows screenshot](../../frontend/artwork/snap/tinsparrows.png)

## Play

The ready-made ROM is [release/tinsparrows.bin](release/tinsparrows.bin). On Windows double-click `play.cmd`, or run:

```
mame genesis -cart <full path to>/release/tinsparrows.bin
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

Needs the tools described in the [main README](../../README.md). The script regenerates art and maps from `tools/make_assets.py`, builds `out/rom.bin` and copies it to `release/tinsparrows.bin`.

## Status

Tested in MAME 0.289 on Windows with scripted input: start, movement, firing, destroying a hut, mission change, losing all tries. The mission change test set the win condition directly in memory.

Not tested: a full game played by hand, difficulty balance, sound, the cabinet.
