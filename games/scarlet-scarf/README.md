# Scarlet Scarf

An original adventure platformer for the Sega Mega Drive, in the genre of fluid, cinematic jumping and climbing games: a courier with a red scarf crosses a mountain monastery by night. Hero, setting, animations, levels and code are original. This is a work in progress, not a finished game.

## Play

The ready-made ROM is [release/scarletscarf.bin](release/scarletscarf.bin). On Windows double-click `play.cmd` or use the game menu.

| Action | Pad | MAME default key |
|---|---|---|
| Run | Left / Right | Arrow keys |
| Careful step (stops at edges, safe on spikes) | B + direction | Left Alt + arrow |
| Leap (longer when running) | A | Left Ctrl |
| Jump up and grab a ledge; hold up to climb | Up | Up arrow |
| Lower yourself over an edge, or let go | Down | Down arrow |
| Start / confirm | Start | 1 |

## What there is

- 12 screens, three floors high, with gaps, spikes, ledges and an exit door.
- The hero is animated from key poses of a skeleton, so the frames blend smoothly.
- A fall of two floors, or the spikes, are fatal; one floor is safe.
- `tools/check_level.py` checks that the exit can be reached.

## What is missing

Guards and sword fights, gates and pressure plates, loose floor, a time limit, several levels, sound effects beyond the first ones.

## Build

`sh build.sh` (tools: see the [main README](../../README.md)).

## Status

Tested in MAME 0.289 with scripted input: running, leaps over one-, two- and three-column gaps, jump and climb up, lowering and letting go, a one-floor fall, spikes (careful step and run), the exit. Not tested: a full run by hand, sound, the cabinet.
