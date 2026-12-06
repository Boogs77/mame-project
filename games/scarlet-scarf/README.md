# Scarlet Scarf

An original adventure platformer for the Sega Mega Drive, in the genre of fluid, cinematic jumping and climbing games: a courier with a red scarf crosses a mountain monastery by night. Hero, setting, levels, art and code are original; the movements follow free motion capture recordings of real people. This is a work in progress, not a finished game.

![Scarlet Scarf screenshot](../../frontend/artwork/snap/scarletscarf.png)

## Play

The ready-made ROM is [release/scarletscarf.bin](release/scarletscarf.bin). On Windows double-click `play.cmd` or use the game menu.

| Action | Pad | MAME default key |
|---|---|---|
| One step | Tap Left / Right | Arrow keys |
| Run (wind-up first, skid to stop) | Hold Left / Right | Arrow keys |
| Turn round (with a skid when running) | The opposite direction | Arrow keys |
| Careful walk (stops at edges, safe on spikes) | B + direction | Left Alt + arrow |
| Leap: short from standing, long from a run | A | Left Ctrl |
| Catch a ledge in front while leaping or falling | Hold B in the air | Left Alt |
| Jump up and grab a ledge; hold up to climb | Up | Up arrow |
| Lower yourself over an edge behind you, or let go | Down | Down arrow |
| Crouch (away from such an edge); crawl | Down; Down + Left / Right | Down arrow; with Left / Right |
| Start / confirm | Start | 1 |

## What there is

- 13 screens, three floors high, with gaps, spikes, ledges and an exit door.
- Screens 1-4 are the outer courtyard in its new look: the night sky, moon, peaks and the distant monastery on one plane, snowy cut-stone walkways on the other, animated braziers and banners, falling snow ([setting design](SETTING.md)). Screens 5-13 still have the first, plainer backdrop.
- Heavy movement: wind-up, single step, skid, turn on the spot, skid turn, a crouch before the standing leap, landings. Once started, a move is carried through; an early press of A is remembered for a moment.
- The hero is drawn by `tools/figure.py` over poses from `tools/animations.py` (64x64 frames; the main moves have 12 to 16). Running, walking, starting, stopping, turning, leaping and landing follow [motion capture takes](mocap/README.md); hanging, climbing, falling and lying are posed by hand with limbs of fixed length. The run and walk cycles advance with the ground covered, so the feet do not slide.
- Catching: with B held, a leap that falls short still takes hold of the far edge (or of an edge one floor up). Screen 5 has a gap that can only be crossed this way. Hanging from the bottom floor puts the hero mostly below the screen.
- Crouching and crawling: screen 1 has a low slab that stops anyone standing, running or leaping; nobody stands up under it.
- Falls: one floor is safe, two cost a point of health with a hard landing. Spikes are fatal.
- `tools/check_level.py` checks that the exit can be reached without getting hurt.

## Planned movement

The next moves and their rules are in the [movement design](MOVEMENT.md). The new look of the monastery is planned in the [setting design](SETTING.md).

## What is missing

Guards and sword fights, gates and pressure plates, loose floor, a time limit, several levels, sound effects beyond the first ones.

## Build

`sh build.sh` (tools: see the [main README](../../README.md)). The art needs Python with Pillow and NumPy.

## Credits

Motion capture data: [mocap.cs.cmu.edu](http://mocap.cs.cmu.edu/). The database was created with funding from NSF EIA-0196217.

## Status

Tested in MAME 0.289 with scripted input ([tools/test_moves.lua](tools/test_moves.lua)): single step, wind-up and run, skid, both turns, standing and running leap, crouching, the low slab and crawling under it, catching a far ledge and one a floor up, climbing and letting go afterwards, falls of one and two floors, careful walk at an edge, and a run through all 13 screens to the exit. Not tested: the feel by hand, lowering over an edge and spikes walked carefully since the new movement, sound, the cabinet.
