# Scarlet Scarf: movement design

Decisions taken on 4 December 2026. Steps 1 to 3, the fall rule and the new motion-captured figure are in the game; step 4 is not.

## Feel and animation

- **Heavy and realistic:** every move has a wind-up and an ending, and once started it is carried through.
- **Smoother animation:** about 12-16 frames for the main moves instead of 8, in a 64x64 frame (the hero is as tall as before).
- **Reference:** movements follow free [motion capture takes](mocap/README.md) of real people. Footage or frames of existing games are not used.
- The first hand-posed puppet was rejected on 4 December; the run drawn over motion capture was approved the same day.

## Controls (joystick and three buttons)

| Input | Move |
|---|---|
| Left / Right | Short tap: one step. Held: wind-up, then run |
| B held + direction | Careful walk, stops at edges |
| B held in the air | Grab a ledge |
| A | Leap |
| Up | Jump up, grab a ledge, climb |
| Down | Lower over an edge or let go; crouch away from an edge; with Left / Right, crawl |
| C | Sword |

## Rules

- **Leap:** fixed distance, one from standing and a longer one from a run. No steering in the air.
- **Falls:** one floor is safe; two floors cost one health point, with a hard landing; three or more are fatal.

## Order of work

Each step is tried by hand before the next one starts.

1. **Start, stop and turn** (built, waiting to be tried by hand): wind-up, run, skid when stopping, turn-around (with a skid when running).
2. **Grab in flight** (built, waiting to be tried by hand): catch the far ledge during a leap, hold up to climb or down to let go. A ledge is caught while the feet are 8 to 40 px below it and the edge is from 8 px behind to 14 px ahead. It stretches a running leap to a gap of three columns.
3. **Crouch and crawl** (built, waiting to be tried by hand): down away from an edge behind, 10 frames down and up; crawling at 0.4 px per frame, stopping at edges; low slabs (`_` in the level) that only a crawler passes. The poses are made by hand.
4. **Sword:** draw, advance, strike, parry; needs a guard to try it against.

## Current timings

At 60 frames per second; the constants are at the top of `src/main.c`.

| Move | Frames | Distance |
|---|---|---|
| Single step (tap shorter than 12 frames) | 34 | about 15 px |
| Wind-up to full speed | 24 | about 22 px |
| Running (as recorded) | one cycle of about 75 px | 1.75 px per frame |
| Careful walk | one cycle of about 34 px | 0.6 px per frame |
| Skid to a stop | 21, then 4 still | about 20 px |
| Turn on the spot | 16 | none |
| Skid turn | 32 | skid, then straight into the second half of the wind-up |
| Standing leap | 8 crouching, 30 in the air | about 61 px |
| Running leap | 30 in the air | about 96 px |
| Climb up | 48 | |
| Hard landing | 54 | |

A floor column is 32 px wide.

## Rule for the levels

 `tools/check_level.py` must follow every change to what the hero can do.

## Still open

- Whether the timings above feel right: to be tuned by playing.
- The first screens did not need redrawing: the scripted run gets through all 12. Whether they feel fair is to be judged by hand.
- Sword fights: how a guard behaves, how many hits, whether the hero can run past.
