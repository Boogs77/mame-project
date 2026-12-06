# Sunday Sevens V (vertical)

Vertical-screen version of [Sunday Sevens](../sunday-sevens/) for the vertical cabinet: same game and rules, the pitch stands upright on a 224x320 screen with the goals at top and bottom, so you see much more of the pitch ahead. **MAME must run it with `-rol`** (`play.cmd` does); on a vertical monitor MAME already rotates games with `rol 1` in `mame.ini`.

![Sunday Sevens V screenshot](../../frontend/artwork/snap/sundaysevensv.png)

How: the game logic is unchanged and works on the upright pitch (the pad is not rotated). Only the drawing is rotated: `tools/make_assets.py` rotates the pitch and sprites by 90 degrees, `src/main.c` converts sprite and scroll positions, shows the HUD in two lines and uses a rotated font on a 28 x 40 text grid. Keep it in step with the horizontal game: a change to `games/sunday-sevens` is made here too.

Tests: `tools/test_vertical.lua` (title, kick-off, run, shot) and `tools/test_demo.lua` (the computer plays; screenshot every 500 frames), both run with `mame genesis -rol -cart out/rom.bin -autoboot_script ...`. Not played by hand yet.


An original seven-a-side football game seen from above for the Sega Mega Drive, in the genre of fast top-down football games. Name, teams, graphics, sounds and code are our own. Work in progress.

## Play

The ready-made ROM is [release/sundaysevens-v.bin](release/sundaysevens-v.bin). On Windows double-click `play.cmd` or use the game menu.

| Action | Pad | MAME default key |
|---|---|---|
| Run | D-pad | Arrow keys |
| Short pass (with the ball) | Tap A | Left Ctrl |
| Shot (with the ball) | Hold A, release | Left Ctrl |
| High ball | B | Left Alt |
| Slide tackle (away from the ball) | A | Left Ctrl |
| Bend the ball | D-pad just after kicking | Arrow keys |
| Choose a team (title screen) | Left / Right | Arrow keys |
| Against the computer / pause | Start on pad 1 | 1 |
| Two players | Start on pad 2 (title screen) | 2 |

## What there is

- Twenty Italian cities in their traditional kits (the line-up of the 2026-27 top division, without club names or badges) and four invented clubs, with a change kit when two sides look alike; a scrolling pitch, two halves of two minutes, a draw is possible.
- The ball is nudged ahead of the runner and can be lost on a sharp turn.
- Goalkeepers move by themselves. Goals, throw-ins, corners and goal kicks.
- After 15 seconds on the title screen the computer plays both teams.

## What is missing

Fouls, offside, penalties, extra time, tournament, player names. Throw-ins and corners are taken like a kick on the ground. Two players cannot share a team.

## Build

`sh build.sh` (tools: see the [main README](../../README.md)).

## Status

Tested in MAME 0.289 with scripted input ([tools/test_match.lua](tools/test_match.lua)): kick off, running with the ball, pause, and a whole match played by the computer through half time and full time (3-3) back to the title. Not tested: playing by hand, two players, bending the ball, sound, the cabinet. The run animation is waiting for approval.
